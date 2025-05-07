/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  xconn.c.
*  Author              :  D.White
*  Originated          :  18/04/2001
*
*  Description:            This source file contains functions which implement xconnections
*                        configure/destroy, resource allocation to make possible
*                        xconnection streaming, various manipulations of the sort
*                        get xconn if core connection is known, actions called from
*                        the service monitor task.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.93  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:16:28  $
*
******************************************************************************/

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_pvr.h"
#include "shimip.h"
#include "hdishim_common.h"
#endif

#ifdef NSK2_NEXUS
#include "nexus_pid_channel.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apirtc.h"

/* Intermodule includes*/
#include "tv_core.h"
#include "coretask.h"
#include "hx_vcr.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "rtc.h"
#include "svmevent.h"
#include "plbsvm.h"
#include "dvb.h"
#include "vodsupt.h"
#include "si_nq.h"
#include "trgsvm.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "coredbg.h"
#include "svmdvbsi.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "pes.h"
#include "nwplbsi.h"
/* GET - IP  CQ1134276 */
#include "coresock.h"
#include "netutils.h"


#ifdef SERVICE_GRP_DISCOVERY
#include "servgrp.h"
#endif /* SERVICE_GRP_DISCOVERY */
#include "private_data.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "pmt_rcpb.h"
#include "svmvideo.h"
#include "fro_prod.h"
#include "svmmain.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "compctrl.h"
#include "eitscan.h"
#include "nwf_prod.h"
#ifdef IP_CMDC_SI_CLIENT
#include "provmgr.h"
#endif
#ifdef ENABLE_SATCR_SUPPORT
#include "satcr.h"
#endif
#ifdef ENABLE_MHC_SUPPORT
#include "svmmhc.h"
#endif
#include "stepscan.h"
#include "context.h"
#include "core_cfg.h"
#ifdef ENABLE_MHSI_SUPPORT
#include "svmmhsi.h"
#endif
#ifdef ENABLE_MHC_SDLM_CLIENT
#include "svmsdlm.h"
#endif

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
#include "svm_xcon_resmon.h"
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef ENABLE_DAI_SDK_SESSION
#include "api_dai_sdk.h"
#endif

#include "svmdrm.h"

#ifdef ENABLE_CONTENT_STREAMING
#include "svm_remote_device.h"
#include "svm_play_to_http.h"
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#include "apicdb.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "bfs.h"
#include "eitsc.h"
#include "crcommon.h"
#include "cdb.h"
#include "eitscan.h"
#include "cdb.h"
#include "cdbevent.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_common.h"
#include "api_cmm.h"
#include "svmhnsm.h"
#endif

#ifdef ENABLE_PVR_WITH_DRM
#include "file_hdl.h"
#endif
#include "null_cons_desc.h"

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#include "svmhybrid.h"
#endif
#ifdef ENABLE_HOME_TS_UPDATE
#include "svmhtupdate.h"
#endif

#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
#include "svmipcdld.h"
#endif

#include "api_cmm.h"

#ifdef ENABLE_MEDIA_GATEWAY
#include "hnsm_common.h"
#include "svmhnsm.h"
#endif

#ifdef NSK2_NEXUS
UBYTE GetHdiEstypeFromStreamtype(UBYTE stream_type);
#endif

#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

/***************************************************************
 *        LABEL DEFINITIONS
 ***************************************************************/

#define INVALID_DEVICE_NUM          0xFFFFFFFF
#define INVALID_FRONTEND_NUM        (255)

/* Atmost Two live xconnections, one in running state and other in pending state can exist. */
#define MAX_ACTIVE_LIVE_XCONNECTIONS          (4)

#define MAX_ATTEMPTS_TO_POST_DESTROY_EV_TO_DBM   (10)
#define ASSERTING assert(0)

/* GET - IP  CQ1134276 */
#ifndef MAX_IPV4_ADDR_LENGTH
#define MAX_IPV4_ADDR_LENGTH (16)
#endif

#ifndef MAX_PORT_STR_LEN
#define MAX_PORT_STR_LEN (6)
#endif

#ifdef ENABLE_USB_FRONTEND_SUPPORT
#define MAX_XCONNECTION_PENDING_ON_USB_FRONTEND  ( 3 )
#endif

/* GET - IP  CQ1134276 */

/***************************************************************
 *        STRUCTURES
 ***************************************************************/

/* We are using a common semaphore to protect all the xconnection
structures because sometimes we have access to all the
xconnections in the same step */
typedef struct xconn_semaphore
{
    OS_EVENT *semaphore;
    UBYTE locked;            /* to know if semaphore is already locked */
    UBYTE task_id;            /* to allow the same task calling lock several times */
}XCONN_SEMAPHORE;

/***************************************************************
 *        GLOBAL VARIABLES
 ***************************************************************/
extern SERVICE_REF registered_home_ts[MAX_NUM_OF_HOME_TS_REGISTERED];
extern UBYTE num_of_ts_id_registered;
extern DELIVERY_DESC null_consumer_descriptor;
extern USHORT null_ts_id;
extern USHORT null_network_id;
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
extern BOOLEAN is_ipc_sw_dld_enabled;
#endif
#ifdef ENABLE_HOME_TS_UPDATE
extern BOOLEAN g_null_descriptor_updated;
#endif

/***************************************************************
 *        LOCAL VARIABLES
 ***************************************************************/
/* semaphore structure */
static XCONN_SEMAPHORE xc_sync = {
    NULL,
    0,
    0
};

#ifdef USE_OSAL_INTERFACE_API
OSAL_MUTEX xconn_mutex;
#endif

#ifdef ENABLE_DAI_SDK_SESSION
/* callback function pointer registered by DAI SDK Session component to monitor
   Live xconnection status */
static XCONN_DAI_SESSION_CLBK f_dai_session_callback = NULL;
#endif
#ifdef FEATURE_DAI_SDK
static BOOLEAN f_is_substititution_running = FALSE;
#endif

/* Configured connections array: active and pending xconnections */
static CORE_CONNECTION xc_core_connections[MAX_XCONNECTIONS];

/* Counters of pending xconnection on some resources */
static ULONG xc_pending_on_sat_frontend = 0;
static ULONG xc_pending_on_cable_frontend = 0;
static ULONG xc_pending_on_dtt_frontend = 0;
static ULONG xc_pending_on_play_file = 0;
static ULONG xc_pending_on_record_file = 0;
static ULONG xc_pending_on_nwf_frontend = 0;
/* GET - IP  CQ1134276 */
static ULONG xc_pending_on_ip_frontend = 0;


/* Decoders are especified by PSC, so a pending xconnection has to wait for a
especific decoder, that's why we are using an array. */
static ULONG xc_pending_on_context[MAX_CONTEXT] = {0};

/* Variable to create a different xconnection number every time */
static ULONG xc_seed_xconnection = XCONNECTION_INVALID;

/* PMT available sem - used to hold up APISelectComponent() */
static OS_EVENT *pmt_avail_sem = NULL;
static USHORT pmt_avail_count; /* keep count of pend/post */

/*handle should  unique each time*/
static ULONG f_unique_xconn_handle = XCONNECTION_HANDLE_INVALID;

#ifdef HOME_TS_FROM_DEFAULT_ENTRY_POINT
USHORT default_home_network_id  = INVALID_NETWORK_ID;
USHORT default_home_transport_id = INVALID_TS_ID;
#endif

/* XLOCATORs used for null consumer xconnections */
XLOCATOR xc_null_src_xlocator =
{
    {
        {
            XLOCATOR_TYPE_EVENT_DVB_SI,
            {0, 0},    /* event_id */
            {0, 0},    /* service_id */
            {0, 0},    /* transport_stream_id */
            {0, 0}    /* original_network_id */
        }
    }
};

XLOCATOR xc_null_dest_xlocator =
{
    {
        {
            XLOCATOR_TYPE_UNSPECIFIED,
            /* No more fields are needed here */
        }
    }
};

/* Array of timers used by Service Monitor (decoder modules and frontends) */
SVM_TIMER svm_timers_array[MAX_TIMERS_SVM];

STATUS XCGetDecoderByXconn(XCONNECTION xconnection, DEVICE_NO *decoder_no);

extern BOOLEAN ForcedDldImminent(void);
extern STATUS XCGetCurrentServiceRef(XCONNECTION xconnection, SERVICE_REF *service_ref);

extern STATUS XCCheckFrontEndAndCreateNullConsumer(DELIVERY_DESC *new_descriptor);
extern void XCUpdateConnectivityArray(DEVICE_NO demux_no, ULONG capability);

extern void Cal_HandleNewIpAddress(void);
#ifdef ENABLE_ABR_LIVE_STREAMING
extern void RestoreDefaultStopMode(VIDEO_STOP_MODES mode);
extern VIDEO_STOP_MODES GetCurrentDefaultFreezeFrameMode(void);
#endif

extern STATUS APIGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type);

extern STATUS APIGetCurrentTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref);

STATUS XCCreateNullConsumer(XCONNECTION xconnection);

/***************************************************************
 *        LOCAL FUNCTION PROTOTYPES
 ***************************************************************/

static STATUS XCRequestConfigureSharingXConnection(CORE_CONNECTION *pcc,
                                            XRESOURCE_TYPE resource_to_share);
static STATUS XCGetAvailableXConnStruct(CORE_CONNECTION **pcc);
static STATUS XCEstablishXConnection(CORE_CONNECTION *pcc);
static STATUS XCSendEventsOnCreation(CORE_CONNECTION *pcc);
static STATUS XCPendingXConnection(CORE_CONNECTION *pcc);
static STATUS XCAllocateProdDemuxCons(CORE_CONNECTION *pcc);
static STATUS XCAllocateAsManyResources(CORE_CONNECTION *pcc);
static STATUS XCAllocateDemux(CORE_CONNECTION *pcc);
static STATUS XCAllocateDemuxConsumer(CORE_CONNECTION *pcc);
static STATUS XCAllocateProducerDemux(CORE_CONNECTION *pcc);
static STATUS XCCheckIfXConnIsAllowed(XCONNTYPE conn_type);
static STATUS XCCheckIfPendingXConnIsAllowed(const XLOCATOR *src_cfg,
    const XLOCATOR *dest_cfg, XCONNTYPE conn_type);
static STATUS XCInitXConnResources(CORE_CONNECTION *pcc);
static STATUS XCDestroyXConnection(CORE_CONNECTION *pcc);
static void XCAddPendingProducer(const XLOCATOR *src_cfg, PRODUCER_DEV_TYPE device_type);
static void XCAddPendingConsumer(const XLOCATOR *dest_cfg);
static void XCSubPendingProducer(const XLOCATOR *src_cfg, PRODUCER_DEV_TYPE device_type);
static void XCSubPendingConsumer(const XLOCATOR *dest_cfg);
static XCONNECTION GetUniqueXConnection(void);
static STATUS XCSendEventsOnDestruction(XCONNECTION xconnection);
static void XCSendPendingProducerEvents(CORE_CONNECTION *pcc);
static void XCNotifyXconnStatusToApp(CORE_CONNECTION *pcc, XCONNSTATUS xc_status);
static void   XCAllocateSharingProducer (CORE_CONNECTION *pcc, XC_PRODUCER *pprod);
static STATUS XCGetHomeNetworkDeviceData(PRODUCER_DEV_TYPE *home_network_device_type,
                                             DEVICE_NO *home_device_number);

static void XCUpdateXconnStopSettings(CORE_CONNECTION *pcc, SVM_PL_STOP_XCONN *stop_xconn);

static void XCNotifyDisconnectedToClient(CORE_CONNECTION *pcc, XCONN_DISCONNECT_RESULT result);

#if !defined(COMMON_XCONNECTION_ENHANCEMENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
static STATUS XCCheckLegacyNullConsumer(XCONNECTION *reference_xconnection);
static XCONNECTION XCGetLegacyXConnectionGlobalSiTables(XCONNECTION xconnection_destroyed);
#endif

#ifdef HOME_TS_FROM_DEFAULT_ENTRY_POINT
static void UpdateDefaultHomeTsRef(void);
#endif

#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
STATUS ActionXtvSize(void *payload);
XSTATUS CORE_CONN_Notify_XTVMemory_Status(char  status ,  void * PnPDevInfo);
XSTATUS CORE_CONN_Notify_XTVSize(ULONG size );
#endif
/*** CQ679078 ***/
/* GET - IP  CQ1134276 */
BOOLEAN XCIsIPMEProducer(XCONNECTION xconn);

#ifdef COMMON_XCONNECTION_ENHANCEMENT
static STATUS XCCheckEnhancedNullConsumer(XCONNECTION *reference_xconnection);
static XCONNECTION XCGetEnhancedXConnectionGlobalSiTables(XCONNECTION xconnection_destroyed);
static BOOLEAN XCIsTunerFreeForNull(void);
static STATUS XCCheckForNullConsumerDestruction(CORE_CONNECTION *pnc,
                                             XCONNECTION *reference_xconnection,
                                             DEVICE_NO null_front_end_number );
static BOOLEAN XCCheckPendingXconnections( BOOLEAN null_present,
                                             DEVICE_NO null_front_end_number );
static STATUS XCCheckIfSameSource(CORE_CONNECTION *live_pcc, CORE_CONNECTION *rec_pcc,
                                             BOOLEAN *same_source);
static BOOLEAN XCIsXconnPendingOnNullConsFrontend(CORE_CONNECTION *core_conn,
                                             PRODUCER_DEV_TYPE home_network_device_type,
                                             BOOLEAN null_present, UBYTE null_frontend_number );
#else
#endif
#if !defined(COMMON_XCONNECTION_ENHANCEMENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
static BOOLEAN XCIsPendingProducerOnDefaultFrontend(CORE_CONNECTION * coreCon,
                                             PRODUCER_DEV_TYPE home_network_device_type,
                                             DEVICE_NO home_device_number);
#endif /* COMMON_XCONNECTION_ENHANCEMENT */

#ifdef ENABLE_MHC_SUPPORT
static STATUS XCInitXConnectionsHandlerList(XCONNECTION xconn,
                                NOTIFICATION_CLIENT_LIST * client_list);
#else
static STATUS XCInitXConnectionsHandlerList(XCONNECTION xconn,
                                NOTIFICATION_HANDLER_LIST *handler_list);
#endif

static BOOLEAN IsNullConsumerOnRegisteredTS(void);
static void XCupdateIPGlobalXconnection(XCONNECTION xconn);

#ifdef ENABLE_SATCR_SUPPORT
extern DISEQC_SWITCH_MODE GetDiSEqCSwitchMode(void);
#endif /* ENABLE_SATCR_SUPPORT */

#if !defined(COMMON_XCONNECTION_ENHANCEMENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
static void XCCheckServiceGrpDiscovery(void);
/* CQ:1255893 */
static BOOLEAN XCIsXconnPendingOnNullConsDemux(CORE_CONNECTION *pcc,
                                             PRODUCER_DEV_TYPE frontend_device_type,
                                             DEVICE_NO frontend_device_number);
static void XCDestroySGDXconn(XCONNECTION sgd_xconnection);
#endif /* COMMON_XCONNECTION_ENHANCEMENT */

static void XCFreeSGDXconnResources(CORE_CONNECTION *pcc);

/* CQ 779812 */
static BOOLEAN XCIsXconnSharedAndSICApresent(XCONNECTION xconn);
STATUS XCCheckTunerExists(PRODUCER_DEV_TYPE desc_type);
static STATUS ExtractIP(UBYTE *url, ULONG *ip);
static STATUS ExtractPort(UBYTE *url, USHORT *port);
static STATUS XCSendDestroyEvToDBM(XCONNECTION xconnection);
#ifdef IP_CMDC_SI_CLIENT
static STATUS AddEMMMulticastAddress(XCONNECTION ref_xconn);
static STATUS ProcessPrivEMMInfo(PRIV_PROV_EMM_STREAM_INFO *priv_emm_info, XCONNECTION ref_xconn);
static void PopulateCasID(PRIV_PROV_EMM_STREAM_INFO *priv_emm_info);
#endif

static STATUS XCAllocateConsumer (CORE_CONNECTION *pcc);

static STATUS XCGetSharedDemuxIndex(CORE_CONNECTION *pcc, UBYTE *shared_index);
static STATUS InitXConnResources (CORE_CONNECTION * pcc);

#ifdef ENABLE_DEMUX_SHARING
static void  XCAllocateSharingDemux(CORE_CONNECTION *pcc, XC_DEMUX  *pdemux);
#endif

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(ENABLE_DEMUX_SHARING) && (defined(ENABLE_MEDIA_GATEWAY) || defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN))
static CORE_CONNECTION *XCFindDemuxSharingConnection(CORE_CONNECTION *pcc, CORE_CONNECTION *tuner_sharing_pcc);
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef ENABLE_USB_FRONTEND_SUPPORT
static STATUS XCCheckIfPendingXConnIsAllowedWithUSBFESupport(const XLOCATOR *src_cfg, const XLOCATOR *dest_cfg,
                                                             XCONNTYPE conn_type);
static STATUS XCCheckXconnPendingOnUSBFrontEnd (PRODUCER_DEV_TYPE prod_type);
static void XCHandleExternalFrontendAttachment(PRODUCER_DEV_TYPE prod_type,UBYTE tuner_no);
static void XCHandleExternalFrontendDetachment(PRODUCER_DEV_TYPE prod_type,UBYTE tuner_no);
static void XCSendEventsOnFrontendDetach (CORE_CONNECTION *pcc);
static PROD_DEVICE_STATE XCGetProducerConnectivity(const XLOCATOR *src_cfg,
                                           DEVICE_NO device,
                                           PRODUCER_DEV_TYPE device_type);

#endif
static STATUS AllocateResForTuningMonitoring( XCONNECTION xconnection, DEVICE_NO tuner_no,
                                              PRODUCER_DEV_TYPE prod_dev_type );

#ifdef ENABLE_XADS_SUPPORT
extern STATUS ExtractPrivateStreamComponentInfo(
                                USHORT           service_id,
                                XCONNECTION      xconnection,
                                UBYTE            *stream_type,
                                ULONG            *sub_stream_type,
                                DESCRIPTOR_TAGS  *stream_content,
                                USHORT           *es_pid);
#endif /*ENABLE_XADS_SUPPORT*/

static STATUS XCConfigureDrmLicense(CORE_CONNECTION *pcc);
static STATUS XCSetNullLicenseId(CORE_CONNECTION *pcc);
STATUS XCGetSharedProducerIndex(CORE_CONNECTION *pcc, UBYTE *shared_index);
STATUS XCFreeXConnResources(CORE_CONNECTION *pcc);
void XCAllocateResources(CORE_CONNECTION *pcc);
STATUS XCFreeXConnProdDemux(CORE_CONNECTION *pcc);

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
static void UpdateReconfigureState(CORE_CONNECTION *pcc);
static void CheckAndTriggerReconfigure(CORE_CONNECTION *pcc, XC_RECONFIG_STATE_MACHINE reconfig_state);
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
static STATUS XCGetSharedCoreConn(XCONNECTION xconnection, CORE_CONNECTION **shared_xconn_pcc);
#if defined(ENABLE_DRM_ABR) || defined(ENABLE_ABR_CLEAR)
extern void AbrHandleLastPlayPosition(XCONNECTION xcon,XCONNTYPE conn_type);
#endif

#ifdef FEATURE_DEBUG_DIAGNOSTICS
static STATUS GetXconnTypeString(XCONNTYPE conn_type, USHORT ch_no, BOOLEAN rb_flag, BYTE *xconn_type_string, UBYTE xconn_type_string_size);
static void GetFrontEndTypeString(PRODUCER_DEV_TYPE selected_fe, BYTE *frontend_type_string, UBYTE frontend_type_string_size);
static void GetLockedStatusString(CORE_CONNECTION *pcc, BYTE *status_string, UBYTE status_string_size);
static void IPFrontEndGetLockedStatusString(CORE_CONNECTION *pcons, BYTE *status_string, UBYTE status_string_size);
static void GetDeliveryInfoString(CORE_CONNECTION *pcc, BYTE *del_info_string, UBYTE del_info_string_size, BOOLEAN fetch_si_xconn_info);
static STATUS GetXconnInfoString(CORE_CONNECTION *pcc, BYTE *xconn_type_string, BYTE *xconn_info_string, UBYTE xconn_info_string_size, BOOLEAN fetch_si_xconn_info);
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
static BOOLEAN IsMulticastContent(CORE_CONNECTION *pcc);
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
void HNSM_GetServiceRefFromGatewayContentURI(UBYTE* gateway_content_uri, SERVICE_REF *serv_ref);
#endif

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
static XCONNECTION CheckIfDelayConfigDueToPendingXcon(const CORE_CONNECTION* const pcc);
static XCONNECTION CheckAndGetPrevPendingLiveXcon(const CORE_CONNECTION* const pcc);
static BOOLEAN IsXconnPending(XCONNECTION xconnection);
static void ResumeXconsWaitingOnGivenXcon(XCONNECTION xconnection,
                                          BOOLEAN is_xconn_destroyed);
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

/*******************************************************************************
 *        FUNCTIONS
 ******************************************************************************/

#ifdef ENABLE_DAI_SDK_SESSION
/*****************************************************************************
 *  Function Name : XCONN_RegisterDAISessionCallback
 ****************************************************************************/
 /*!
 *  \brief      Called by DAI SDK to add a xconnection monitoring session.
 *
 *  \param[in]  callback - Callback function pointer
 *
 *  \return     OK      - xconnection monitor added successfully.
 *              NOT_OK  - failure.
 *
 *  NOTE:      If callback = NULL will de-register the previous callback.
 *
 *****************************************************************************/
STATUS XCONN_RegisterDAISessionCallback(XCONN_DAI_SESSION_CLBK callback)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                "XCONN_RegisterDAISessionCallback",
                                "callback 0x%X",callback));
    f_dai_session_callback = callback;
    return OK;
}

/*****************************************************************************
 *  Function Name : XCONN_GetDAISessionCallback
 ****************************************************************************/
 /*!
 *  \brief      Gets the callback function pointer registered by DAI SDK
 *
 *  \param[out] callback - pointer to Callback function
 *
 *  \return     OK      - If successful.
 *              NOT_OK  - failure.
 *
 *
 *****************************************************************************/
STATUS XCONN_GetDAISessionCallback(XCONN_DAI_SESSION_CLBK *callback)
{
    STATUS status = OK;
    if(callback == NULL)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "SVM_XCON_RESMON_GetDAISCCallback",
                                "callback parameter is NULL"));
        status = NOT_OK;
    }
    else
    {
        *callback = f_dai_session_callback;
    }
    return status;
}
#endif /* ENABLE_DAI_SDK_SESSION */

#ifdef FEATURE_DAI_SDK
/*******************************************************************************
 *  Function Name : XCONN_IsSubstitutionRunning
 ******************************************************************************/
 /*!
 *  \brief          This function returns if substitution is running or not.
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \return         TRUE if substitution is running
 *                  FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN XCONN_IsSubstitutionRunning()
{
    XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "XCONN_IsSubstitutionRunning",
                "%s",  f_is_substititution_running?"TRUE":"FALSE" ));

    return f_is_substititution_running;
}

/*******************************************************************************
 *  Function Name : XCONN_NotifySubstitutionStatus
 ******************************************************************************/
 /*!
 *  \brief          This function is ad substitution status notification from da-sdk
 *                  depending on type of notification suitable handling is done
 *
 *  \param[in]      subst_status - ad substitution status.
 *  \param[out]     None
 *
 *  \return         OK if success
 *                  NOT_OK in case of any failures
 *
 ******************************************************************************/
STATUS XCONN_NotifySubstitutionStatus( XCONN_DAI_SESSION_AD_SUBST_EVENT *subst_payload)
{
    STATUS status = OK;
    PL_DAI_ADS_SUBST_STATUS pl_ads_subst_status;
#ifdef DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE
    MODULE          *subtitle_mod;
    CORE_CONNECTION *pcc = NULL;
#endif /* DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE */

    XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "XCONN_NotifySubstitutionStatus",
                "xconn %u, transition_type %d", subst_payload->xconn, subst_payload->transition_type));

    switch(subst_payload->transition_type)
    {
        case E_XCONN_DAI_SESSION_LIVE_TO_SUBST_TRANSITION:
            f_is_substititution_running = TRUE;
            SuspendSubtitles();
            ClearStoredAudioLanguageChangeInfo();
            pl_ads_subst_status.subst_status = DAI_ADS_LIVE_TO_SUBST_TRANSITION;
            pl_ads_subst_status.xconn = subst_payload->xconn;
            status = OSQEasyPost(&pl_ads_subst_status, sizeof(pl_ads_subst_status), APP_EV_QUEUE,
                             OSGetTaskID(), APP_TASK, EV_DAI_ADS_SUBST_TRANSITION_STATUS);
            break;
        case E_XCONN_DAI_SESSION_SUBST_TO_LIVE_TRANSITION:
            f_is_substititution_running = FALSE;
            ResumeSubtitles();
#ifdef DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE
            /* During live to ad transition subtitle is suspended and subtitle CA enable status is set as FALSE.
             * During Ad to live transition, resume the subtitle and need to set the subtitle CA enable status
             * as TRUE here, instead of XCDecoderCARun API call
             */
            if (XCGetCoreConnection(subst_payload->xconn, &pcc) == OK)
            {
                subtitle_mod = ((XC_DECODER_CONSUMER*)(pcc->pcons))->modules[CT_SUBTITLES];
                if (CS_RUNNING == ComponentState(subtitle_mod))
                {
                    HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus(TRUE);
                }
            }
#endif /* DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE */
            RestoreAudioLanguageChange();
            pl_ads_subst_status.subst_status = DAI_ADS_SUBST_TO_LIVE_TRANSITION;
            pl_ads_subst_status.xconn = subst_payload->xconn;
            status = OSQEasyPost(&pl_ads_subst_status, sizeof(pl_ads_subst_status), APP_EV_QUEUE,
                             OSGetTaskID(), APP_TASK, EV_DAI_ADS_SUBST_TRANSITION_STATUS);
            break;
        default:
            XCONN_LEVEL2_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCONN_NotifySubstitutionStatus",
                "status = XSTATUS_PARAM_ERROR"));
            status = NOT_OK;
            break;
    }

    return status;
}

#endif /* FEATURE_DAI_SDK */

/*******************************************************************************
 *
 *  Function Name : XCInitXConnectionsAndTimers
 *  Description   : Initialise xconnection related structures. It must be
 *        called only once, before any processing with xconnections.
 *
 *  Parameters    : void
 *  Changes       : xc_core_connections, svm_timers_array
 *  Returns       : void
 *
 ******************************************************************************/
void XCInitXConnectionsAndTimers(void)
{
    USHORT i;

    XCGetLock();
    /* set inuse field in the coreconnection array to 0 */
    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        xc_core_connections[i].state = XC_AVAILABLE;
    }
    XCFreeLock();

    /* Initialise other arrays related to xconnections */
    for (i = 0; i < MAX_TIMERS_SVM; i++)
    {
         /* initialise array of svm timers as not used */
         svm_timers_array[i].in_use = FALSE;
    }
}


/*******************************************************************************
 *
 *  Function Name : XCRequestConfigureXConnection
 *  Description   : Function called from PSC XMW_CONN_Configure to allocate
 *        a structure in the array xc_core_connection and to initialise it with
 *        the parameters of the xconnection (Xlocators, conntype, etc). It also
 *        get an xconnection number to be returned to PSC.
 *        This information stored in the structure is going to be used later
 *        to try to establish the xconnection.
 *        If the PSC wanst to create an xconnection sharing a resource with
 *        an already created xconn, it checks if that is allowed.
 *
 *  Parameters    :
 *        XCONNTYPE conn_type: xconnection type.
 *        XLOCATOR *src_cfg: pointer to source information.
 *        XLOCATOR *dest_cfg: pointer to destination information.
 *        XCONNECTION *xconnection: output pointer to xconnection number.
 *        XCONNECTION existing_xconnection: xconn to share resource
 *  Changes       : the slot allocated in xc_core_connection.
 *                    the seed of xconnection number generation.
 *  Returns       :
 *        OK: if slot initialised properly with xlocators and conn_id.
 *        NO_RESOURCE_AVAILABLE: if no slot available.
 *        NOT_OK: sharing resource parameters are not ok
 *
 ******************************************************************************/
STATUS XCRequestConfigureXConnection(XCONNTYPE conn_type, XCONNID conn_id,
        const XLOCATOR *src_cfg, const XLOCATOR *dest_cfg, XCONNECTION *xconnection,
        XCONNECTION existing_xconnection)
{
    STATUS status;
    CORE_CONNECTION *pcc;
    UBYTE i;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCRequestConfigureXConnection", "XCONN_DBG - at[%u] XCRequestConfigureXConnection", OSTimeGet()));

    if (ForcedDldImminent() == TRUE
#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
            && conn_type == XCONNTYPE_SCHEDULED_RECORD
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
       )
    {
        /* CQ759810: [IN][S13]: STB stuck on force download EMM trigger.
         * If XMW_CONN_Configure does not return XSTATUS_ASYNCHRONOUS for a scheduled recording xconnection,
         * XTV continuously calls XMW_CONN_Configure and starves other tasks */

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCRequestConfigureXConnection", "In Download window returns - XSTATUS_ASYNCHRONOUS"));
        return (XSTATUS_ASYNCHRONOUS);
    }

    /* Though normally we lock/unlock around each individual access, in this */
    /* function we lock around the whole lot as there are so many accesses   */
    XCGetLock();

    /* New xconnection without sharing any resource */

    /* Get available slot in xc_core_connection array */
    status = XCGetAvailableXConnStruct(&pcc);

    if (status == OK)
    {
        /* Initialise availability as allocated */
        pcc->state = XC_ALLOCATED;

        /* Reset resource pointers */
        pcc->pprod = NULL;
        pcc->pdemux = NULL;
        pcc->pcons = NULL;

        /* Store static connection identifier */
        pcc->conn_type = conn_type;
        pcc->conn_id = conn_id;

        /*CQ01708856 -  Even though this initialization is not required for all types of xconnection, since
        the members are part of the pcc, we are initializing them here. */
        InitialiseServiceControl(pcc);

        /* Store Existing X connection to share the resource */
        pcc->existing_xconnection = existing_xconnection;

        /* Copy XLOCATOR to CORE_CONNECTION */
        memcpy(&pcc->src_cfg,src_cfg,sizeof(XLOCATOR));
        memcpy(&pcc->dest_cfg,dest_cfg,sizeof(XLOCATOR));

        /* Initialise xconnection number */
        if (conn_type == XCONNTYPE_NULL_CONSUMER)
        {
            /* Null consumer uses always the same number */
            pcc->xconnection = (XCONNECTION) NULL_CONSUMER_XCONNECTION;
        }
        else
        {
            pcc->xconnection = GetUniqueXConnection();
        }

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
        pcc->expected_to_release = FALSE;
        pcc->xconn_delaying_config = XCONNECTION_INVALID;

#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        /* RESMON is used when SCD is enabled. See if there is a better share with any of the
         * internal xconnections automatically created with SERVMON directly without XTV */
        (void) SVM_XCON_RESMON_CheckResources(pcc->xconnection);
#endif

        /* XCInitXConnectionsHandlerList will set it if notification needed */
        pcc->notify_client = (UBYTE)FALSE;
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        /* Set output parameter with xconnection number */
        *xconnection = pcc->xconnection;

#ifdef FEATURE_DAI_SDK
        /* Initialise Substitution status */
        pcc->isLiveSubstAvailable = XFALSE;
#endif
        /* Clear the producer events */
        for (i=0; i<PRODUCER_MAX_INIT_EVENTS; i++)
        {
            pcc->event_buffer[i].msg_ev = EV_NONE;
        }

    }

    XCFreeLock();

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCRequestConfigureXConnection", "New X - %u, returns - 0x%x", *xconnection, status));

    return(status);
}

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(ENABLE_DEMUX_SHARING) && (defined(ENABLE_MEDIA_GATEWAY) || defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN))
static CORE_CONNECTION *XCFindDemuxSharingConnection(CORE_CONNECTION *pcc, CORE_CONNECTION *tuner_sharing_pcc)
{
    CORE_CONNECTION *demux_sharing_pcc = NULL;
    int i;

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    /* If New or existing tuner sharing XCON is SCD, then we always do DEMUX_SHARING */
    if (((pcc->conn_type == XCONNTYPE_LDAI_SCD)
#ifdef IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL
        && (tuner_sharing_pcc->conn_type != XCONNTYPE_SCHEDULED_RECORD)
#endif /* IRIS_DATA_AVOID_REMUX_SHARING_ON_SAME_TSCHANNEL */
        ) ||
        (tuner_sharing_pcc->conn_type == XCONNTYPE_LDAI_SCD))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "XCFindDemuxSharingConnection",
                          "XCONN_DBG - at[%u] new xconn %d type %u demux sharing with existing xcon %u type %u",
                          OSTimeGet(),
                          pcc->xconnection,
                          pcc->conn_type,
                          tuner_sharing_pcc->xconnection,
                          tuner_sharing_pcc->conn_type));
        demux_sharing_pcc = tuner_sharing_pcc;
    }
    else
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
    {
#ifdef ENABLE_MEDIA_GATEWAY
        /* In case of Media Gateway. Live xconnection is not expected to share demux with Recording and Live streaming xconnection */
        /* It is acheived as follows */
        /* 1. If the new xconnection is live xconnection. Allocate new demux */
        /* 2. If the new xconnection is not live xconnection then demux sharing is allowed. */
        /*
        *      2.1 In case xtv selected a non live xconnection to share the tuner with the new xconnection then
        *          share the demux for the new xconnection with xtv selected xconnection. otherwise try next
        *      2.2 In case xtv selected a live xconnection to share the tuner with the new xconnection then
        *          look for any other non live xconnection sharing the tuner with xtv selected xconnection.
        *          if any other xconnection found share the demux of that xconnection with the new one.
        *          otherwise allocate a new demux for the new xconnection.
        */

        demux_sharing_pcc = NULL;

        if (pcc->conn_type != XCONNTYPE_LIVE_VIEWING)
        {
            if (tuner_sharing_pcc->conn_type != XCONNTYPE_LIVE_VIEWING)
            {
                demux_sharing_pcc = tuner_sharing_pcc;
            }
            else
            {
                for (i=0;i<MAX_XCONN_SHARING_PRODUCER; i++)
                {
                    if ((tuner_sharing_pcc->pprod != NULL)
                        && (tuner_sharing_pcc->pprod->pcc[i] != NULL)
                        && (tuner_sharing_pcc->pprod->pcc[i] != pcc)
                        && (tuner_sharing_pcc->pprod->pcc[i]->conn_type != XCONNTYPE_LIVE_VIEWING)
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Demux Sharing with SCD will be always explicitly specified */
                        && (tuner_sharing_pcc->pprod->pcc[i]->conn_type != XCONNTYPE_LDAI_SCD))
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
                    {
                        demux_sharing_pcc = tuner_sharing_pcc->pprod->pcc[i];

                        XCONN_LEVEL3_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                           "XCFindDemuxSharingConnection","XCONN_DBG - at[%u] xconn %d type %u demux xcon %u type %u tuner xcon %u type %u",
                                           OSTimeGet(),
                                           pcc->xconnection,
                                           pcc->conn_type,
                                           demux_sharing_pcc->xconnection,
                                           demux_sharing_pcc->conn_type,
                                           tuner_sharing_pcc->xconnection,
                                           tuner_sharing_pcc->conn_type));

                        break;
                    }
                }
            }
        }
#else
#if !defined(ENABLE_DEMUX_SHARING_ONLY_FOR_SCD)
    demux_sharing_pcc = tuner_sharing_pcc;
#endif
#endif /* ENABLE_MEDIA_GATEWAY */
    }

    return demux_sharing_pcc;
}

XCONNECTION XCGetDemuxSharingConnection(CORE_CONNECTION *pcc)
{
    CORE_CONNECTION *demux_sharing_pcc = NULL;
    CORE_CONNECTION *tuner_sharing_pcc = NULL;

    XCONNECTION demux_sharing_xcon = INVALID_XCONNECTION;

    if (pcc->existing_xconnection != 0)
    {
        if (XCGetCoreConnection(pcc->existing_xconnection, &tuner_sharing_pcc) == OK)
        {
            /*no need to check null for tuner_sharing_pcc */
            demux_sharing_pcc = XCFindDemuxSharingConnection(pcc, tuner_sharing_pcc);

            if (demux_sharing_pcc != NULL)
            {
                demux_sharing_xcon = demux_sharing_pcc->xconnection;
            }
        }
    }

    return demux_sharing_xcon;
}
#endif/* defined(ENABLE_DEMUX_SHARING) && (defined(ENABLE_MEDIA_GATEWAY) || defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)) */
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */


static BOOLEAN IsTransportStreamSharingAllowedForConnType(XCONNTYPE conn_type)
{
    switch (conn_type)
    {
        /* Any combination of LIVE and SCHED_RECORD (linear/pvod/bdl) are allowed to
         * share tuner if on the same transport stream */
        case XCONNTYPE_LIVE_VIEWING:
        case XCONNTYPE_SCHEDULED_RECORD:
            return TRUE;

        default:
            return FALSE;
    }
}

/*******************************************************************************
 *
 *  Function Name : XCRequestConfigureSharingXConnection
 *  Description   : Initialisation of the ALLOCATED xconnection with Sharing
 *                  resources.
 *                  If the PSC wants to create an xconnection sharing a resource
 *                  with an already created xconn, it checks if that is allowed.
 *
 *  Parameters    :
 *                  CORE_CONNECTION *pcc pointer to ALLOCATED xconnection
 *                  XRESOURCE_TYPE resource_to_share: currently only tuner
                                                      is possible
 *  Changes       : none
 *  Returns       : OK: if allowed
 *                  NO_RESOURCE_AVAILABLE: if no slot available.
 *                  NOT_OK: sharing resource parameters are not ok
 *
 ******************************************************************************/
static STATUS XCRequestConfigureSharingXConnection(CORE_CONNECTION *pcc, XRESOURCE_TYPE resource_to_share)
{
    STATUS status = OK;
    CORE_CONNECTION *share_pcc = NULL;
    XBOOL pIs_same_service = XFALSE;

    /*lint -e717*/
    do
    {

#ifdef CORE_XCONN_LEVEL1_DBG
        if (pcc->existing_xconnection != XCONNECTION_INVALID)
        {
            if (XCGetCoreConnection(pcc->existing_xconnection, &share_pcc) == OK)
            {
                DVB_EVENT_REF dvb_event_ref_share = {0};
                DVB_EVENT_REF dvb_event_ref_new = {0};

                ConvertXLocatorToDVB (&(pcc->src_cfg.type.event), &dvb_event_ref_new);

                ConvertXLocatorToDVB (&(share_pcc->src_cfg.type.event), &dvb_event_ref_share);

                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCRequestConfigureSharingXConnection", "** Sharing ** X - %u, Locator - <%x, %x, %x>",
                            pcc->existing_xconnection,
                            dvb_event_ref_share.service_id,
                            dvb_event_ref_share.transport_stream_id,
                            dvb_event_ref_share.original_network_id));

                 XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCRequestConfigureSharingXConnection", "** New ** X - %u, Locator - <%x, %x, %x>",
                            pcc->xconnection,
                            dvb_event_ref_new.service_id,
                            dvb_event_ref_new.transport_stream_id,
                            dvb_event_ref_new.original_network_id));
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCRequestConfigureSharingXConnection", "** Sharing ** X - %u, INVALID CONNECTION To SHARE", pcc->existing_xconnection));
            }
        }
#endif /* CORE_XCONN_LEVEL1_DBG */

        XCGetLock();

        /* Sharing resources */
        if (pcc->existing_xconnection == XCONNECTION_INVALID)
        {
            break;    /* NOTE: Return STATUS = OK to continue, incase the resources are not being shared */
        }

        if (resource_to_share != (XRESOURCE_TYPE)XRESOURCE_TYPE_TUNER)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCRequestConfigureSharingXConnection",
                             "resource_to_share 0x%x must be TUNER", resource_to_share));
            status = NO_RESOURCE_AVAILABLE;    /* only tuner can be shared for now */
            break;
        }

        if (XCGetCoreConnection(pcc->existing_xconnection, &share_pcc) != OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCRequestConfigureSharingXConnection",
                             "existing_xconnection %u not found", pcc->existing_xconnection));
            status = NOT_OK;    /* xconnection number not valid */
            break;
        }

        if ((XMW_LOCATOR_IsSameService(&share_pcc->src_cfg.type.event,
                                       &pcc->src_cfg.type.event,
                                       &pIs_same_service) != XSTATUS_OK) ||
                                       (pIs_same_service != XTRUE))
        {
#ifdef FEATURE_DAI_TUNER_SHARING
            /* On projects where FEATURE_DAI_TUNER_SHARING is enabled, LIVE, RECORD, BDL-REC are
               allowed to share tuner if they are on same transport stream */
            if (IsTransportStreamSharingAllowedForConnType(pcc->conn_type) &&
                IsTransportStreamSharingAllowedForConnType(share_pcc->conn_type))
            {
                if ((XMW_LOCATOR_IsSameTransportStream(&share_pcc->src_cfg.type.event,
                                                       &pcc->src_cfg.type.event,
                                                       &pIs_same_service) != XSTATUS_OK) ||
                                                       (pIs_same_service != XTRUE))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCRequestConfigureSharingXConnection",
                                     "ONID and TSID are not same for share_pcc->conn_type %u pcc->conn_type %u",
                                     share_pcc->conn_type, pcc->conn_type));
                    status = NOT_OK; /* PSC trying to share tuner for different transport streams */
                    break;
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "XCRequestConfigureSharingXConnection",
                                      "Same Transport Stream sharing between share_pcc %u and pcc %u",
                                      share_pcc->xconnection, pcc->xconnection));
                }
            }
            else
#endif /* FEATURE_DAI_TUNER_SHARING */
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
            if ((pcc->conn_type == XCONNTYPE_LDAI_SCD) &&
                    (share_pcc->conn_type == XCONNTYPE_NULL_CONSUMER))
            {
                MW_EVENT_REF mw_event_ref = {0};
                XBOOL is_eventid_valid = XFALSE;

                if (XSTATUS_OK != XMW_LOCATOR_ReadEvent(&pcc->src_cfg,
                                                        &is_eventid_valid,
                                                        &mw_event_ref))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                      "XCRequestConfigureSharingXConnection",
                                      "XMW_LOCATOR_ReadEvent() failed"));
                    status = NOT_OK;
                    break;
                }

                if ((mw_event_ref.original_network_id != null_network_id) ||
                    (mw_event_ref.transport_stream_id != null_ts_id))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "XCRequestConfigureSharingXConnection",
                                      "ONID and TSID not same - NULLCONS %u [%u %u] and SCD %u [%u %u]",
                                      share_pcc->xconnection, null_network_id, null_ts_id,
                                      pcc->xconnection, mw_event_ref.original_network_id,
                                      mw_event_ref.transport_stream_id));
                    /* This may happen rarely in case NULLCONS has been retuned after RESMON
                       has checked but before DAI-SDK configure. We fail the XCON so that
                       DAI-SDK and RESMON can recheck the available opportunities */
                    status = NOT_OK;
                    break;
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                                      "XCRequestConfigureSharingXConnection",
                                      "Same TS sharing between NULLCONS pcc %u and SCD pcc %u",
                                      share_pcc->xconnection, pcc->xconnection));
                }
            }
            /* If New or existing tuner sharing XCON is SCD, then same transport stream sharing allowed */
            else if ((pcc->conn_type == XCONNTYPE_LDAI_SCD) ||
                        (share_pcc->conn_type == XCONNTYPE_LDAI_SCD))
            {
                if ((XMW_LOCATOR_IsSameTransportStream(&share_pcc->src_cfg.type.event,
                                                       &pcc->src_cfg.type.event,
                                                       &pIs_same_service) != XSTATUS_OK) ||
                                                       (pIs_same_service != XTRUE))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCRequestConfigureSharingXConnection",
                                     "ONID and TSID are not same for share_pcc->conn_type %u pcc->conn_type %u",
                                     share_pcc->conn_type, pcc->conn_type));
                    status = NOT_OK; /* DAI-SDK trying to share tuner for different transport streams */
                    break;
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "XCRequestConfigureSharingXConnection",
                                      "Same Transport Stream sharing between share_pcc %u and pcc %u",
                                      share_pcc->xconnection, pcc->xconnection));
                }
            }
            else
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCRequestConfigureSharingXConnection",
                                  "Different service for share_pcc->conn_type %u pcc->conn_type %u",
                                  share_pcc->conn_type, pcc->conn_type));
                status = NOT_OK;  /* PSC trying to share in different channel */
                break;
            }
        }

        if (share_pcc->pprod == NULL)
        {
            status = NOT_OK;    /* we don't allow sharing if xconn is pending */
            break;
        }

        XCAllocateSharingProducer(pcc, share_pcc->pprod);

        if (pcc->pprod == NULL)
        {
            status = NOT_OK; /* Failed to share producer*/
            break;
        }

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCRequestConfigureSharingXConnection",
                        "share_pcc->conn_type %u pcc->conn_type %u", share_pcc->conn_type,
                        pcc->conn_type));

#ifdef ENABLE_DEMUX_SHARING

       /* CR 1273069 - IP PVR - Demux Sharing support */
       /* Note: Before Enabling the demux sharing support for SAT/CAB/TERR/IP except Memory FE,
       number of section filters availability need to be checked against
       the number of tables we request for LIVE + REC + SI.
       Reason, LIVE + REC + SI Monitoring will happen together when demux is  shared,
       For Memory FE , SI monitoring is on NULL connection always as we will have 4 FE for IP PVR boxes,
       need not to worry for this FE..*/
       if ((share_pcc->pdemux != NULL)
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
        && (TRUE == IsMulticastContent(pcc))
#endif
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(ENABLE_MEDIA_GATEWAY) || defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        && ((share_pcc = XCFindDemuxSharingConnection(pcc,share_pcc)) !=NULL)
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
        )
       {
            XCAllocateSharingDemux (pcc, share_pcc->pdemux);

            if (pcc->pdemux == NULL)
            {
                status = NOT_OK;/* Failed to share demux*/
            }
        }
#endif

    }while (0);
        /*lint -e717*/

    XCFreeLock();

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCRequestConfigureSharingXConnection", "Returns - 0x%x", status));
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : XCAllocateSharingProducer
 *  Description      : Initialise the producer structure with the sharing resource.
 *
 *  Parameters    :
 *                  CORE_CONNECTION *pcc pointer to ALLOCATED xconnection
 *                  XC_PRODUCER *pprod -pointer to shared producer
 *  Changes       : none
 *  Returns       : OK: if allowed
 *                  NO_RESOURCE_AVAILABLE: if no slot available.
 *                  NOT_OK: sharing resource parameters are not ok
 *
 ******************************************************************************/
static void   XCAllocateSharingProducer (CORE_CONNECTION *pcc, XC_PRODUCER *pprod)
{
    UBYTE i = 0;

    /* find an empty slot in pcc pointer array in producer */
    for (i = 0; i < MAX_XCONN_SHARING_PRODUCER; i++)
    {
        if (pprod->pcc[i] == NULL)
        {
            break;
        }
    }

    if (i < MAX_XCONN_SHARING_PRODUCER)
    {
        /* Initialise availability as pending
           (we already have the producer)
           and increase pending counter of consumer */
        pcc->state = XC_PENDING;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        if (pcc->is_xcon_reconfig != XC_RECONFIG_TRIGGERED)
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
        {
            XCAddPendingConsumer(&pcc->dest_cfg);
        }
        /* Assign shared producer */
        pcc->pprod = pprod;
        pcc->pprod->pcc[i] = pcc;

        /* Load service_id and event_id from XLOCATOR into CORE_CONNECTION fields */
        XCLoadXLocatorInCoreConn(pcc, &pcc->src_cfg);
    }
    else
    {
         /* the producer is already being shared by maximum allowed connections */
         XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                            "XCAllocateSharingProducer",
                                            "Failed to share the producer" ));
    }

    return;

}

#ifdef ENABLE_DEMUX_SHARING
/*******************************************************************************
 *
 *  Function Name : XCAllocateSharingDemux
 *  Description   :  initialise the demux structure with the sharing resource.
 *
 *  Parameters    :
 *                  CORE_CONNECTION *pcc pointer to ALLOCATED xconnection
 *                  XRESOURCE_TYPE resource_to_share: currently only tuner
                                                      is possible
 *  Changes       : none
 *  Returns       : OK: if allowed
 *                  NO_RESOURCE_AVAILABLE: if no slot available.
 *                  NOT_OK: sharing resource parameters are not ok
 *
 ******************************************************************************/
    /* CR 1273069 - IP PVR - Demux Sharing support */
static void  XCAllocateSharingDemux(CORE_CONNECTION *pcc, XC_DEMUX  *pdemux)
{
    UBYTE i = 0;

    /* find an empty slot in pcc pointer array in producer */
    for (i = 0; i < MAX_XCONN_SHARING_DEMUX; i++)
    {
        if (pdemux->pcc[i] == NULL)
        {
            break;
        }
    }

    if (i < MAX_XCONN_SHARING_DEMUX)
    {
        /* Assign shared demux */
        pcc->pdemux = pdemux;
        pcc->pdemux->pcc[i] = pcc;
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCAllocateSharingDemux", "Demux is shared"));

    }
    else
    {
        /* the demux is already being shared */
        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCAllocateSharingDemux", "Failed to share the Demux"));
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : XCGetAvailableXConnStruct
 *  Description   : Look for an empty slot in xc_core_connection.
 *
 *  Parameters    :
 *        CORE_CONNECTION **pcc: output pointer to empty structure.
 *  Changes       : None.
 *  Returns       :
 *        OK: if empty slot in pointer.
 *        NO_RESOURCE_AVAILABLE: if no free slots.
 *
 ******************************************************************************/
static STATUS XCGetAvailableXConnStruct(CORE_CONNECTION **pcc)
{
    USHORT free_slot;
    STATUS status = NO_RESOURCE_AVAILABLE;

    /* find a spare slot to store Xconnection details in */
    for (free_slot = 0; free_slot < MAX_XCONNECTIONS; free_slot++)
    {
        if (xc_core_connections[free_slot].state == XC_AVAILABLE)
        {
            status = OK;
            *pcc = &xc_core_connections[free_slot];
#ifdef HANDLE_PMT_UPDATE_DURING_RECORD
            (*pcc)->stopped_internally = FALSE;
#endif
#ifdef ENABLE_PVR_WITH_DRM
            (*pcc)->drm_licenseinfo_set = FALSE;
#endif

            break;
        }
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCInitXConnectionsHandlerList
 *  Description      :
 *
 *  Parameters      : void
 *  Changes          : xc_core_connections, svm_timers_array
 *  Returns            : void
 *
 ******************************************************************************/
#ifdef ENABLE_MHC_SUPPORT
static STATUS XCInitXConnectionsHandlerList(XCONNECTION xconn,
                                NOTIFICATION_CLIENT_LIST * client_list)
#else
static STATUS XCInitXConnectionsHandlerList(XCONNECTION xconn,
                                NOTIFICATION_HANDLER_LIST *handler_list)
#endif

{
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;

    status = XCGetCoreConnection(xconn,&pcc);

    if(OK == status)
    {
    #ifdef ENABLE_MHC_SUPPORT
        if(NULL != client_list)
    #else
        if(NULL != handler_list)
    #endif
        {
             /* Check if notification must be sent to PSC */
                if ((XCONNTYPE_NULL_CONSUMER != pcc->conn_type) &&
                    (XCONNTYPE_TUNING_MONITORING != pcc->conn_type))
                {
                    pcc->notify_client = (UBYTE)TRUE;
#ifdef ENABLE_MHC_SUPPORT
                    pcc->client_list = *client_list;
#else
                    pcc->notification_functions = *handler_list;
#endif
                }
                else
                {
                    pcc->notify_client = (UBYTE)FALSE;
                }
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
    return(status);
}


/**********************************************************************/
/* Function: CORE_CONN_Free                                       */
/*                                                                     */
/* Description:  Release the connection.                               */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS_OK             on successful completion                   */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.    */
/*   XSTATUS_ERROR          otherwise                                  */
/*                                                                     */
/* Parameters:                                                         */
/*   XCONNECTION    IN   connection to be released                     */
/***********************************************************************/
XSTATUS CORE_CONN_Free(XCONNECTION xconnection)
{
    SVM_PL_FREE_XCONNECTION payload;
    XSTATUS xstatus = XSTATUS_ERROR;
    XC_STATE_MACHINE xc_state;
    STATUS status;

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Free", "CCA CORE_CONN_Free %d conn %d", OSTimeGet(), xconnection));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Free", "( X - %u )", xconnection));

    XCGetLock();
    status = XCIsValid(xconnection, &xc_state);
    XCFreeLock();

    if (status != OK) /* check for xconnection to be valid */
    {
        /* If xconnection doesn't exist, it is because the Core has released the
        xconnection already (problem configuring resources). We report status
        OK to the PSC in this case. */
        xstatus = XSTATUS_OK;
    }
    else
    {
        payload.xconnection = xconnection;

        /* Post information to free xconnection and resources asynchronously */
        if (OSQEasyPost(&payload, sizeof(SVM_PL_FREE_XCONNECTION), SVM_EV_QUEUE,
            PSC_TASK, SVM_TASK, SVM_EV_FREE_XCONNECTION) == OK)
        {
            xstatus = XSTATUS_ASYNCHRONOUS;
        }
        else
        {
            xstatus = XSTATUS_PARAM_ERROR;
        }
    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Free", "CCA %d conn %d status 0x%X", OSTimeGet(), xconnection, xstatus));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Free", "Returns - 0x%X", xstatus));

    return(xstatus);

}

/*********************************************************************/
/* Function: CORE_CONN_Configure                                      */
/*                                                                   */
/* Description:  Configure an XCONNECTION                            */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_IN_USE         the resources required are in use        */
/*     XSTATUS_ASYNCHRONOUS    if a notification is expected to follow. */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCONNID        IN   ID of the connection to be configured       */
/*   XLOCATOR       IN   Src of the connection                       */
/*   XLOCATOR       IN   Destination of the connection.              */
/*   XCONNECTION*   OUT  unique handle that identifies this          */
/*                       configuration                               */
/*   XCONNECTION    IN     Existing Xconnection to share a resource     */
/*                         with. For non sharing == XCONNECTION_INVALID*/
/*   XRESOURCE_TYPE  IN     Bit mask of which type of resource to share.*/
/*********************************************************************/
#ifdef ENABLE_MHC_SUPPORT
XSTATUS CORE_CONN_Configure ( XCONNID       conn_id,
                            const XLOCATOR      *src_cfg,
                            const XLOCATOR      *dest_cfg,
                                  XCONNECTION   *new_connection,
                                  XCONNECTION   existing_connection,
                                  XRESOURCE_TYPE resource_to_share,
                                  NOTIFICATION_CLIENT_LIST *client_list)
#else
XSTATUS CORE_CONN_Configure ( XCONNID       conn_id,
                            const XLOCATOR      *src_cfg,
                            const XLOCATOR      *dest_cfg,
                                  XCONNECTION   *new_connection,
                                  XCONNECTION   existing_connection,
                                  XRESOURCE_TYPE resource_to_share,
                                  NOTIFICATION_HANDLER_LIST *handler_list)
#endif
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SVM_PL_CREATE_XCONNECTION  payload_configure_xconnection;
    XCONNTYPE xconn_type;
    STATUS status = NOT_OK;
    SVM_PL_EITSC_SCANCODE payload_eitscan;
    ULONG msg_ev = SVM_EV_CREATE_XCONNECTION;

    /* Change PSC static xconnection into xconnection type used by Core */
    if (XCChangeToXconnType (conn_id, &xconn_type, (XLOCATOR *)src_cfg) != OK)
    {
        return (XSTATUS_PARAM_ERROR);
    }

    {
        DVB_EVENT_REF dvb_event_ref = {0};

     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "---- XMW_CONN_Configure ----"));
     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Connection ID - %u", conn_id));
     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Existing X connection - %u", existing_connection));
     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Resource to Share - %u",resource_to_share));
     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source Locator Tag - 0x%x, Destination Locator Tag - 0x%x", src_cfg->type.event.tag, dest_cfg->type.event.tag));

        switch ((ULONG)xconn_type)
        {
            case XCONNTYPE_LIVE_VIEWING:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config LIVE"));
                ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - Event Locator <%x, %x, %x, %x>", dvb_event_ref.event_id, dvb_event_ref.service_id, dvb_event_ref.transport_stream_id, dvb_event_ref.original_network_id));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Decoder ID - %u", dest_cfg->type.decoder.decoder_id));
#ifdef CORE_XCONN_LEVEL2_DBG
                {
                    UBYTE service_name[40] = {0};
                    SERVICE_REF serv_ref = {0};
                    USHORT chnl_lcn = 0;
                    serv_ref.original_network_id = dvb_event_ref.original_network_id;
                    serv_ref.transport_stream_id = dvb_event_ref.transport_stream_id;
                    serv_ref.service_id = dvb_event_ref.service_id;
                    ExtractServiceName(&serv_ref, service_name, 40);
                    if(ServiceRefToPseudoCh(&serv_ref,&chnl_lcn,BAT) != OK)
                    {
                        if(ServiceRefToPseudoCh(&serv_ref,&chnl_lcn,NIT) != OK)
                        {
                            ServiceRefToPseudoCh(&serv_ref,&chnl_lcn,SDT);
                        }
                    }
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"CORE_CONN_Configure","CCA XMW_CONN_Configure_Live serv [%s], LCN [%d]", service_name, chnl_lcn));
                }
#endif /* CORE_XCONN_LEVEL2_DBG */

                break;
#ifdef ENABLE_USBCAM_SUPPORT
            case XCONNTYPE_USBCAM_LIVE_VIEWING:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config USBCAM LIVE"));
                ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - Event Locator <%x, %x, %x, %x>", dvb_event_ref.event_id, dvb_event_ref.service_id, dvb_event_ref.transport_stream_id, dvb_event_ref.original_network_id));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Decoder ID - %u", dest_cfg->type.decoder.decoder_id));
#ifdef CORE_XCONN_LEVEL2_DBG
                {
                    UBYTE service_name[40] = {0};
                    SERVICE_REF serv_ref = {0};
                    USHORT chnl_lcn = 0;
                    serv_ref.original_network_id = dvb_event_ref.original_network_id;
                    serv_ref.transport_stream_id = dvb_event_ref.transport_stream_id;
                    serv_ref.service_id = dvb_event_ref.service_id;
                    ExtractServiceName(&serv_ref, service_name, 40);
                    if(ServiceRefToPseudoCh(&serv_ref,&chnl_lcn,BAT) != OK)
                    {
                        if(ServiceRefToPseudoCh(&serv_ref,&chnl_lcn,NIT) != OK)
                        {
                            ServiceRefToPseudoCh(&serv_ref,&chnl_lcn,SDT);
                        }
                    }
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"CORE_CONN_Configure","CCA XMW_CONN_Configure_USBCAM_Live serv [%s], LCN [%d]", service_name, chnl_lcn));
                }
#endif /* CORE_XCONN_LEVEL2_DBG */
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config USBCAM LIVE completed"));
                break;
#endif

            case XCONNTYPE_SCHEDULED_RECORD:
#ifdef ENABLE_XTV_SUPPORT
#ifdef ENABLE_BDL_SUPPORT
                if(dest_cfg->type.file.tag == XLOCATOR_TYPE_FILE_BDL)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config BDL-REC"));
                }
                else
#endif /* ENABLE_BDL_SUPPORT */
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config BACKG-REC"));
                }
                ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - Event Locator <%x, %x, %x, %x>", dvb_event_ref.event_id, dvb_event_ref.service_id, dvb_event_ref.transport_stream_id, dvb_event_ref.original_network_id));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - File name - %s", dest_cfg->type.file.file_name));
#else
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Recording not allowed when XTV source is not enabled"));
                ASSERTING;
#endif /* ENABLE_XTV_SUPPORT */
                break;

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Configures the SCD xconnection */
            case XCONNTYPE_LDAI_SCD:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config LDAI_SCD"));
                ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORE_CONN_Configure",
                                 "Source - Event Locator <%x, %x, %x, %x>",
                                 dvb_event_ref.event_id, dvb_event_ref.service_id, dvb_event_ref.transport_stream_id,
                                 dvb_event_ref.original_network_id));
                /* Destination is always NULL for this type xconnection */
                break;
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

            case XCONNTYPE_PLAYBACK:
#ifdef ENABLE_XTV_SUPPORT
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config PLAYBACK"));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - File name - %s", src_cfg->type.file.file_name));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Decoder ID - %u", dest_cfg->type.decoder.decoder_id));
#else
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Playback not allowed when XTV source is not enabled"));
                ASSERTING;
#endif /* ENABLE_XTV_SUPPORT */
                break;

            case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
#ifdef ENABLE_XTV_SUPPORT
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config TRANSCODE PLAY TO NETWORK"));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - File name - %s", src_cfg->type.file.file_name));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Context ID - %u", dest_cfg->type.context.context_id));
#else
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "TRANSCODE PLAY TO NETWORK not allowed when XTV source is not enabled"));
                ASSERTING;
#endif /* ENABLE_XTV_SUPPORT */
                break;

            case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
#ifdef ENABLE_XTV_SUPPORT
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config TRANSCODE PLAY TO STORGAGE"));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - File name - %s", src_cfg->type.file.file_name));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Context ID - %u", dest_cfg->type.context.context_id));
#else
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "TRANSCODE PLAY TO STORGAGE not allowed when XTV source is not enabled"));
                ASSERTING;
#endif /* ENABLE_XTV_SUPPORT */
                break;

           case XCONNTYPE_TRANSFER_TO_NETWORK:
#ifdef ENABLE_XTV_SUPPORT
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config TRANSFER TO NETWORK"));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - File name - %s", src_cfg->type.file.file_name));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Context ID - %u", dest_cfg->type.context.context_id));
#else
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "TRANSFER TO NETWORK not allowed when XTV source is not enabled"));
                ASSERTING;
#endif /* ENABLE_XTV_SUPPORT */
                break;

            case XCONNTYPE_SERVICE_GROUP_DISCOVERY:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config Service Group Discovery"));
                break;
            case XCONNTYPE_NETWORK_FILE_PLAYBACK:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config Network File PLAYBACK"));
                break;
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
            case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
                IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 10", "CORE_CONN_Configure called for STREAM FROM VERTICAL DEVICE"));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config CLIENT STREAM FROM NETWORK"));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - File name - %s", src_cfg->type.ip_program.data.uri));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Context ID - %u", dest_cfg->type.context.context_id));
                break;
#endif

#ifdef ENABLE_MEDIA_GATEWAY
            case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
                MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 9", "CORE_CONN_Configure called LIVE TO VERTICAL DEVICE"));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config LIVE TO VERTICAL DEVICE"));
                ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - Event Locator <%x, %x, %x, %x>", dvb_event_ref.event_id, dvb_event_ref.service_id, dvb_event_ref.transport_stream_id, dvb_event_ref.original_network_id));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Context ID - %u", dest_cfg->type.context.context_id));
                break;

            case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config PLAY_TO_VERTICAL_DEVICE"));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Context ID - %u", dest_cfg->type.context.context_id));
                break;

            case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config LIVE TO HORIZONTAL DEVICE"));
                ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - Event Locator <%x, %x, %x, %x>", dvb_event_ref.event_id, dvb_event_ref.service_id, dvb_event_ref.transport_stream_id, dvb_event_ref.original_network_id));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Context ID - %u", dest_cfg->type.context.context_id));
                break;

            case XCONNTYPE_PLAY_DRM_TO_NETWORK:
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Config PLAY TO HORIZONTAL DEVICE"));
                ConvertXLocatorToDVB (&(src_cfg->type.event), &dvb_event_ref);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Source - File name - %s", src_cfg->type.file.file_name));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure", "Destination - Context ID - %u", dest_cfg->type.context.context_id));
                break;

#endif /* ENABLE_MEDIA_GATEWAY */

            default:
                break;
        }
    }

    if (
        /* check XLOCATOR parameters */
        ((((src_cfg->type.event.tag & 0xF0) != XLOCATOR_TYPE_EVENT_DVB_SI) &&
        ((src_cfg->type.event.tag & 0xF0) != XLOCATOR_TYPE_FILE) &&
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
        ((src_cfg->type.event.tag & 0xF0) != XLOCATOR_TYPE_IP_PROGRAM)) &&
#else
        ((src_cfg->type.event.tag & 0xF0) != XLOCATOR_TYPE_IP_VOD)) &&
#endif
        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
        (((dest_cfg->type.event.tag & 0xF0) != XLOCATOR_TYPE_CONTEXT) &&
        ((dest_cfg->type.event.tag & 0xF0) != XLOCATOR_TYPE_FILE)))
        ||
        /* check xconnection output pointer */
        (new_connection == (XCONNECTION *)NULL)
        ||
        /* in case of decoder, check device number */
        (((dest_cfg->type.event.tag & 0xF0) == XLOCATOR_TYPE_CONTEXT) &&
        (dest_cfg->type.context.context_id >= MAX_CONTEXT))
        )
    {
        xstatus = XSTATUS_PARAM_ERROR;
    }
    else
    {
        status = XCRequestConfigureXConnection(xconn_type, conn_id, src_cfg, dest_cfg,
                    new_connection, existing_connection);
#ifdef ENABLE_MHC_SUPPORT
        XCInitXConnectionsHandlerList((*new_connection),client_list);

#else
        XCInitXConnectionsHandlerList((*new_connection),handler_list);
#endif

        if (status == OK)
        {
            /*On configuration of any type of xconnection(LIVE/PLB/REC),stop eitscan immediately*/
            if(EitscScan_IsRunning())
            {
                payload_eitscan.eitsc_scan_code = EITSC_SCAN_ERR_STOPPED_BY_CORE;
                status = OSQEasyPost(&payload_eitscan,
                                    sizeof(SVM_PL_EITSC_SCANCODE),
                                    SVM_EV_QUEUE,
                                    SVM_TASK,
                                    SVM_TASK,
                                    SVM_EV_EITSC_SCAN_STOP);
            }

#ifdef HOME_TS_MON_ENHANCEMENT
            if(XCONNTYPE_LIVE_VIEWING == xconn_type)
            {
                StopSIMonitoringOnHomeTS();
            }
#endif /* HOME_TS_MON_ENHANCEMENT */
            /* Parameters are correct, "*xconnection" has the dynamic xconn number, and
            the xconnection will be configured asynchronously if posible */
            if(XCONNTYPE_SCHEDULED_RECORD == xconn_type)
            {
#ifdef ENABLE_DIAG_BDL_PROBE
                if(dest_cfg->type.file.tag == XLOCATOR_TYPE_FILE_BDL)
                {
                    DIAG_LOG_BDL_PROBE_XCONN_CONFIGURE(*new_connection);
                }
#endif /*ENABLE_DIAG_BDL_PROBE*/
                (void)SetRecXconnection(*new_connection);
            }

            payload_configure_xconnection.xconnection = *new_connection;
            payload_configure_xconnection.resource_to_share = resource_to_share;

            /* Fix for CQ 646646 : Before posting new xconn event check
            the state of existing xconn */

            if (XCONNECTION_INVALID != existing_connection)
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_CONN_Configure",
                "CCA Check and act based on existing xconn %d state", existing_connection));

                CheckAndActOnExistingXconnState(existing_connection);
            }

            /* Post a different event for Transfer xconn which doesn't go through the normal
               xconn flow */
            if (XCONNTYPE_TRANSFER_TO_NETWORK == xconn_type)
            {
                msg_ev = SVM_EV_CREATE_PSEUDO_XCONN;
            }

            if (OSQEasyPost(&payload_configure_xconnection, sizeof(SVM_PL_CREATE_XCONNECTION),
                            SVM_EV_QUEUE, PSC_TASK, SVM_TASK, msg_ev) == OK)
            {
                /* Notification will be sent later */
                xstatus = XSTATUS_ASYNCHRONOUS;
            }
        }
        else if(status == XSTATUS_ASYNCHRONOUS)
        {
            /* CQ759810: [IN][S13]: STB stuck on force download EMM trigger */
            xstatus = XSTATUS_ASYNCHRONOUS;
        }
        else
        {
            /* Complete if..else ladder. xstatus is XSTATUS_ERROR in other cases */
        }
    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "CORE_CONN_Configure",
                "CCA XMW_CONN_Configure conn %d status 0x%X",
                (new_connection != NULL) ? *new_connection : 0, xstatus));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "CORE_CONN_Configure",
                "XMW_CONN_Configure - New X - %u,  Returns - 0x%X",
                (new_connection != NULL) ? *new_connection : 0, xstatus));

    return(xstatus);
}
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT

XSTATUS CORE_CONN_Notify_XTVSize(ULONG  size )
{

    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status;
    STATUS api_status = ERROR;
    SVM_PL_XTVSize  payload;
    CDB_PL_EITSC_AQUISITION_STOPPED pl;
    SVM_PL_SYNC_RETURN returned_payload={NOT_OK};
    DBM_PL_SYNC_RETURN dbm_returned_payload = {NOT_OK};
    ULONG return_event;
    DBM_PL_EITSC_START_ACQUIRE      eitsc_start_payload;

    payload.size=size;
    pl.halt_on  =  CDB_HALT_ON_MEM_REQUEST;
    xstatus=OSQEasyPostSyncTimeout(&pl, sizeof (CDB_PL_EITSC_AQUISITION_STOPPED), DBM_EV_QUEUE,
                OSGetTaskID(), DBM_TASK, DBM_EV_EITSC_STOP_ACQUIRE, &return_event,
                &dbm_returned_payload, sizeof(dbm_returned_payload),OS_NO_TIMEOUT) ;

    status = OSQEasyPostSyncTimeout(&payload,
                    sizeof(SVM_PL_XTVSize),
                    SVM_EV_QUEUE,
                    OSGetTaskID(),
                    SVM_TASK,
                    SVM_EV_XTVSIZE,
                    &return_event,
                    &returned_payload,
                    sizeof(returned_payload),
                    OS_NO_TIMEOUT);
    if (status == OK)
    {
        api_status = returned_payload.status;
        if (api_status == NOT_OK)
        {
            xstatus = XSTATUS_ERROR;
        }
        else
        {
            eitsc_start_payload.restart_acquisition = FALSE;
            status = OSQEasyPost( &eitsc_start_payload, sizeof (eitsc_start_payload), DBM_EV_QUEUE,OSGetTaskID(),DBM_TASK,DBM_EV_EITSC_START_ACQUIRE);
            xstatus =XSTATUS_OK;
        }
    }
    return xstatus;
}

XSTATUS CORE_CONN_Notify_XTVMemory_Status(char  status ,  void * PnPDevInfo)
{

    XSTATUS xstatus = XSTATUS_ERROR;
    CDB_PL_EITSC_AQUISITION_STOPPED pl;
    PL_PNP_DEVICE_STATUS_EX pnp_dev_status = {0};
    DBM_PL_EITSC_START_ACQUIRE      eitsc_start_payload;



    if (status == OK)
    {
        xstatus = XSTATUS_OK;
        pnp_dev_status.bus_type  = ((XDEV_DISCOVERY_PnP_DEVICE_INFO *)PnPDevInfo)->bus_type;
        pnp_dev_status.device_type = ((XDEV_DISCOVERY_PnP_DEVICE_INFO *)PnPDevInfo)->device_type;
        pnp_dev_status.device_no = ((XDEV_DISCOVERY_PnP_DEVICE_INFO *)PnPDevInfo)->device_no;
        if(((XDEV_DISCOVERY_PnP_DEVICE_INFO *)PnPDevInfo)->action  == XCONMGR_DEV_ADD)
        {
            pnp_dev_status.action = DEVICE_ATTACH;
            NotifyAPP(&pnp_dev_status, DEVICE_EVENT_PLUGGED);

            /*eitsc_start_payload.restart_acquisition = FALSE;
            status = OSQEasyPost( &eitsc_start_payload, sizeof (eitsc_start_payload), DBM_EV_QUEUE,OSGetTaskID(),DBM_TASK,DBM_EV_EITSC_START_ACQUIRE);
            */
        }
        else
        {
            /* post msg to cdb task to deschedule & reschedule the EIT */
            pl.halt_on  =  CDB_HALT_ON_MEM_RELEASE;

            xstatus=OSQEasyPost(&pl, sizeof (CDB_PL_EITSC_AQUISITION_STOPPED), DBM_EV_QUEUE,
            OSGetTaskID(), DBM_TASK, DBM_EV_EITSC_STOP_ACQUIRE) ;
            pnp_dev_status.action = DEVICE_DETACH;
            NotifyAPP(&pnp_dev_status, DEVICE_EVENT_UNPLUGGED);
        }
    }
    return xstatus;
}

STATUS ActionXtvSize(void *payload)
{
    STATUS status = OK;
    USHORT sync_return=0;
    ULONG  Xtvsize =0;
    Xtvsize=((SVM_PL_XTVSize *)payload)->size;
    /*  if EIT collected , drop eit daywise */
    status = CDB_PG_DropDBOnRequest(Xtvsize);
    return status;
}

#endif

/****************************************************************************
*
*  Function Name : XCGenerateXconnHandle
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
XCONNECTION_HANDLE XCGenerateXconnHandle(void)
{
    f_unique_xconn_handle++;

    if (f_unique_xconn_handle == XCONNECTION_HANDLE_ILLEGAL)
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGenerateXconnHandle","Handle reached max value hence reset "));
        f_unique_xconn_handle = 1u;
    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGenerateXconnHandle","return xconn handle[%lu]", f_unique_xconn_handle));

    return f_unique_xconn_handle;
}

/****************************************************************************
*
*  Function Name : XCResetXconnHandle
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void XCResetXconnHandle(void)
{
    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCResetXconnHandle","Reset  to Invalid"));

    f_unique_xconn_handle = XCONNECTION_HANDLE_INVALID;
}

/*******************************************************************************
 *
 *  Function Name : ActionCreateXConnection
 *  Description   : Action function to be executed asynchronously after the PSC
 *        requesting a new xconnection. It tries to establish an xconnection and
 *        if there are no resources available, it tries to pend the xconnection.
 *        Notification of xconnection pending and no resources available are sent
 *        to PSC if necessary.
 *
 *  Parameters    :
 *        void *payload: containing only xconnection.
 *  Changes       : global arrays with xconn structures, producers,
 *                    consumers and demuxes
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
STATUS ActionCreateXConnection(void *payload)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status = NOT_OK;
    BOOLEAN notify_pending = FALSE;
    BOOLEAN check_null_consumer = FALSE;
    BOOLEAN notify_pend_for_sgd = TRUE;
    SVM_PL_CREATE_XCONNECTION *pld = (SVM_PL_CREATE_XCONNECTION *)payload;
    XCONNECTION ref_xconn = XCONNECTION_INVALID;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef ENABLE_USB_FRONTEND_SUPPORT
     PRODUCER_DEV_TYPE device_type = PDT_UNSPECIFIED;
     SERVICE_REF service_ref;
     PL_SERVICE_STATUS app_payload;
#endif

#ifdef ENABLE_DAI_SDK_SESSION
    PRODUCER_DEV_TYPE dev_type = PDT_UNSPECIFIED;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    SERVICE_REF serv_ref;
#endif
    XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"ActionCreateXConnection","CCA conn %d", pld->xconnection));

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCreateXConnection","XCONN_DBG - at[%u] ActionCreateXConnection xconn %d", OSTimeGet(), pld->xconnection, pld->resource_to_share ));

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    /* When SCD feature is enabled, we need to delay Configure of new XCON until
     * dependent XCON gets Configured/Destroyed in below scenarios.
     * => existing share xconnection is in PENDING state if it is waiting for
     *    SCD XCON to free the TUNER. Here new XCON Configure delayed until
     *    existing_xconnection gets Configured or Destroyed.
     * => new XCON is LIVE and previous LIVE XCON is in PENDING state waiting
     *    for SCD XCON to free TUNER. Here new XCON Configure delayed until
     *    previous LIVE XCON gets Configured or Destroyed.
     */
    if (XCGetCoreConnection(pld->xconnection, &pcc) == OK)
    {
        pcc->xconn_delaying_config = CheckIfDelayConfigDueToPendingXcon(pcc);
        if (XCONNECTION_INVALID != pcc->xconn_delaying_config)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ActionCreateXConnection",
                            "XCON %u PENDING so XCON %u (share %u) Config delayed!",
                            pcc->xconn_delaying_config, pcc->xconnection,
                            pcc->existing_xconnection));
            return(OK);
        }
    }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

    if ((XCGetCoreConnection(pld->xconnection, &pcc) == OK) &&
        (XCRequestConfigureSharingXConnection(pcc, pld->resource_to_share) == OK))
    {
#ifdef ENABLE_DAI_SDK_SESSION
        XCGetDeviceTypeFromXLocator(&pcc->src_cfg, &dev_type);

        if((f_dai_session_callback != NULL) &&
           (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
        {
            XCGetServiceRefFromXLocator(&pcc->src_cfg,&serv_ref);
            data.xconn = pld->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            data.service_ref = serv_ref;
            data.is_sat_frontend = (dev_type == PDT_SATFRONTEND);
            f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATE, data);
        }
#endif

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To notify XCONN event with tuning service info */
#ifdef IRIS_LIVE
        XCON_IRIS_HandleCreate(pcc);
#endif
        /* END_IRIS_LIVE */

#ifdef ENABLE_USBCAM_SUPPORT
        if(pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
        {
            pcc->dev_no_usbcam = INVALID_DEVICE_NUM;
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCreateXConnection", "Init pcc->dev_no_usbcam is INVALID"));
        }
#endif

#ifdef FEATURE_DAI_SDK
        if(f_is_substititution_running != FALSE)
        {
            f_is_substititution_running = FALSE;
        }
#endif
        if((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
#ifdef ENABLE_USBCAM_SUPPORT
           (pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) ||
#endif
           (pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"ActionCreateXConnection",
                            "@@PMON@@,trace,mediacon,mc-created,%u,fsnfmt=,hMC=0x%x",
                            pld->xconnection, pld->xconnection));
        }

        /* We need to create if null-consumer needs to be destroyed */
        check_null_consumer = TRUE;
        status = XCEstablishXConnection(pcc);

        if ( ( status == OK) ||
             ( status == PARAMETER_ERROR ) ||
             ( status == HARDWARE_RESTRICTION ) )
        {
            /* Send events to DBM, etc... */
            XCSendEventsOnCreation(pcc);

            /* Notification to PSC will be done later when first PMT arrives */
        }
        /* Inform about pending connections if new resources are allocated */
        else if (status == NO_RESOURCE_AVAILABLE)
        {
/*CQ 01121241*/
#ifdef ENABLE_USB_FRONTEND_SUPPORT
            if(XCGetDeviceTypeFromXLocator(&pcc->src_cfg, &device_type) == OK)
            {
                /*If there is no tuner existing for the request post ntfn to XTV*/
                if (NOT_OK == XCCheckTunerExists(device_type))
                {
                    X48_CONN_Notify_Connected(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNER_DEVICE);

                     /*CQ02386806*/
                     /*When tuning to a DTT service without the tuner connected, status SS_TUNER_NON_EXISTENT
                       should be posted from Core to Application to display an appropriate OSD */
                    XCGetServiceRefFromXLocator(&pcc->src_cfg,&service_ref);
                    app_payload.service_ref.service_id                = service_ref.service_id;
                    app_payload.service_ref.transport_stream_id  = service_ref.transport_stream_id;
                    app_payload.service_ref.original_network_id   = service_ref.original_network_id;
                    app_payload.status = SS_TUNER_NON_EXISTENT;
                    app_payload.xconnection = pcc->xconnection;
                    OSQEasyPost(&app_payload, sizeof(PL_SERVICE_STATUS), APP_EV_QUEUE,
                                           OSGetTaskID(), APP_TASK, EV_SERVICE_STATUS);
                }
            }
#endif
            /* If we already have a live on Zapper or a live & record or 2 records in PVR
               we cannot establish SGD xconnection so it is not required to put SGD into pending

               here we check if Xconn type is that of SGD if yes then we put it to pending
               state only if NULL CONSUMER is present for the below mentioned reasons.
               1) For Zapper NULL CONSUMER will be created by core when application destroys LIVE before configuring SGD
               2) For PVR only xconnection that can be released to configure SGD is NULL.
               So if there is no NULL consumer we won't put SGD into pending as it will remain
               there until some xconn is released.

            */

            if(pcc->conn_type == XCONNTYPE_SERVICE_GROUP_DISCOVERY)
            {

                if(IsNullConsumerPresent() == FALSE)
                {

                    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ActionCreateXConnection","Null Consumer Not Present so SGD is not put to pending"));

                    /* Null consumer is not present so release any allocated resources and notify application. */
                    XCFreeSGDXconnResources(pcc);

                    /* Here SGD xconn cannot go to pending so no need to notify pending */
                    notify_pend_for_sgd = FALSE;

                    /* Here we need not check for NULL CONSUMER if the requested
                       xconn type is of SGD and NULL consumer is not present */
                    check_null_consumer = FALSE;

                }
                else
                {    /* Null consumer x-conn has to be killed if SGD is requested if null consumer x-conn exists,
                      * otherwise SGD will surely fail on typical zapper boxes -  there's only 1 tuner in system,
                      * and at this moment tuner is occupied by null consumer x-conn. */
                    check_null_consumer = TRUE;
                }
            }

            if(TRUE == notify_pend_for_sgd)
            {
                 /* Default to notify the PSC of a pending xconnection
                    Sharing X conn creation logic sets, state to XC_PENDING */
                 status = OK;

                 if (pcc->notify_client)
                 {
                     notify_pending = TRUE;
                 }

                 /* If it's not already pending, allocate as much as we can */
                 if (pcc->state == XC_ALLOCATED)
                 {
                     status = XCPendingXConnection(pcc);
                 }
             }
        }
    }
    else if (NULL != pcc)
    {

       /* Free xconnection structure */
        XCGetLock();
        pcc->state = XC_AVAILABLE;
        XCFreeLock();

        /* Notify the PSC that the xconnection cannot be either established or pending */
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCreateXConnection", "Notify Connected Error Resources Unavailable %d", pld->xconnection));
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
              (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE);
        }

#endif
    }

    /* If xconnection has been totally configured */
    if (check_null_consumer == TRUE)
    {
        /* Check if NULL-consumer has to be destroyed. This has to be done before
        the xconnection was opened. DBM cannot run without and xconnection */
        XCCheckNullConsumer(&ref_xconn);
    }

    if ((notify_pending == TRUE) && (NULL != pcc))
    {
        if (status == OK)
        {
            /* Notify the PSC that the available resources has been configured */
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
            {
                if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_PENDING);
                }
            }
#else
            if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_PENDING);
            }
#endif
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCreateXConnection", "Notify Pending %d", pcc->xconnection));
        }
        else if (status == CANNOT_BE_PENDING)
        /* If we are in the following error situation, xconnection has been
        destroyed, although xconnection number is still available to notify the error
        to PSC */
        {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
            {
                /* Notify the PSC that the xconnection cannot be either established or pending */
                if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE);
                }
            }
#else
            /* Notify the PSC that the xconnection cannot be either established or pending */
            if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE);
            }
#endif
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCreateXConnection", "Notify resources unavailable %d", pcc->xconnection));
        }
    }

        if((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
#ifdef ENABLE_USBCAM_SUPPORT
           (pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) ||
#endif
           (pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"ActionCreateXConnection",
                            "@@PMON@@,trace,mediacon,mc-prepared,%u,fsnfmt=,hMC=0x%x",
                            pcc->xconnection, pcc->xconnection));
        }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCreateXConnection","CCA conn %d status OK", pld->xconnection));

    /* OTHER ERRORS: Both XCEstablishXConnection and XCPendingXConnection can return
    errors when they try to initialise some resource and it is not possible. Error
    notification to PSC are sent from the resource handling afected in that case */
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : IsNullConsumerPresent
 *  Description   : This function checks whether there is a NULL consumer
 *                  already present
 *
 *  Parameters    : None
 *
 *  Changes       : None
 *
 *  Returns       : TRUE - IF Null consumer is present and configured.
 *                  FALSE - If Null consumer is not present.
 *
 ******************************************************************************/

BOOLEAN IsNullConsumerPresent(void)
{

    BOOLEAN status = FALSE;
    UBYTE indx;

    for (indx = 0; indx < MAX_XCONNECTIONS; indx++)
    {
         if((xc_core_connections[indx].conn_type == XCONNTYPE_NULL_CONSUMER) &&
                        (xc_core_connections[indx].state > XC_PENDING))
         {
            status = TRUE;
            break;
         }
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : XCFreeSGDXconnResources
 *  Description   : This function frees the resources assigned to SGD xconn (if any)
 *                  and calls the notify handlers to inform about the same.
 *  Parameters    : CORE_CONNECTION *pcc - pointer to the pcc structure
 *
 *  Changes       : CORE_CONNECTION array.
 *
 *  Returns       :
 ******************************************************************************/

static void XCFreeSGDXconnResources(CORE_CONNECTION *pcc)
{

#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    if(NULL != pcc)
    {

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFreeSGDXconnResources","Freeing the resources for SGD xconn"));

        /* Free if any resources were already allocated */
        XCFreeXConnResources(pcc);

        XCHandleXconnDestroyed(pcc);

        /* Free xconnection structure */
        XCGetLock();
        pcc->state = XC_AVAILABLE;
        XCFreeLock();


        /* Notify the client with reason XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE */
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
              (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE);
        }
#endif

        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          "XCFreeSGDXconnResources",
                          "Notify connected called for %d xconn reason XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE",pcc->xconnection));


        /* here we need to call notify_disconnected also so that the status is sent to the application
           with the reason set in notify_connected handler as the XCONN has already been freed   */
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected))
            {
              (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected)(pcc->xconnection, XCONN_DISCONNECT_RESULT_OKAY);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_disconnected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_disconnected)(pcc->xconnection, XCONN_DISCONNECT_RESULT_OKAY);
        }
#endif

        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          "XCFreeSGDXconnResources",
                          "Notify disconnected called for %d xconn",pcc->xconnection));
    }

}

/*******************************************************************************
 *
 *  Function Name : XCEstablishXConnection
 *  Description   : Function to be called to establish an xconnection when
 *            the PSC request this It also has to be called to establish a previously
 *            pending xconnection when some resources change to free.
 *            In case of requesting xconnection, it tries to allocate producer,
 *            demux and consumer.
 *            In case of pending xconnection, it checks the resources already
 *            configured by that pending xconnection and tries to create the
 *            xconnection. Finally, if the xconnection remains pending, it tries
 *            to establish it without using the pre-configured resources; and
 *            if the xconnection can be established, the pre-configured
 *            resources are freed.
 *
 *  Parameters    :
 *            CORE_CONNECTION *pcc: pointer to the structure to be established.
 *  Changes       :
 *            arrays with xconn, producers, demux and consumers.
 *  Returns       :
 *            NO_RESOUCE_AVAILABLE: if xconnection couldn't be established.
 *            OK: if xconnection was established.
 *            NOT_OK: if there was some unexpected error initialising resources.
 *
 ******************************************************************************/
static STATUS XCEstablishXConnection(CORE_CONNECTION *pcc)
{
    CONSUMER_CLASS *cons_class;
    STATUS status = NO_RESOURCE_AVAILABLE;
    XC_PRODUCER *old_pprod;
    XC_CONSUMER *old_pcons;
    UBYTE producer_xconn_index = 0;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCEstablishXConnection","XCONN_DBG - at[%u] XCEstablishXConnection xconn %d", OSTimeGet(), pcc->xconnection));

    /* Check if the requested xconnection is allowed */
    if (XCCheckIfXConnIsAllowed(pcc->conn_type) == OK)
    {
        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To allocate SWTSP PLAY DEMUX before CORE MAIN DEMUX */
#ifdef IRIS_LIVE
        XCON_IRIS_HandleConfigure(pcc);
#endif
        /* END_IRIS_LIVE */

        /* Check if the xconnection is not pending */
        if (pcc->state == XC_ALLOCATED)
        {
            status = XCAllocateProdDemuxCons(pcc);
        }

        /* The xconnection is already configured, but pending on some resource */
        else if (pcc->state == XC_PENDING)
        {
            /* Initialise status again */
            status = NO_RESOURCE_AVAILABLE;

            /* Copy configured resources, they have to be freed if the xconn can be
            established with other resources */
            old_pprod = pcc->pprod;
            old_pcons = pcc->pcons;

            /* If it has producer and consumer initialised, try get a demux */
            if ((pcc->pprod != NULL) && (pcc->pcons != NULL))
            {
                status = XCAllocateDemux(pcc);
            }

             /* CR 1273069 - IP PVR - Demux Sharing support */

            /* If it has some producer and it is not yet established, try to
            get a demux and a consumer  */
            if ((pcc->pprod != NULL) && (pcc->state == XC_PENDING) )
            {
                if (pcc->pdemux == NULL)
                {
                    status = XCAllocateDemuxConsumer(pcc);
                }
                else
                {
                    status = XCAllocateConsumer (pcc);
                }
            }

            /* Try to allocate alternate producer for stand-alone X connection */
            if (pcc->existing_xconnection == XCONNECTION_INVALID)
            {
                /* If it has some consumer and it is not yet established, try to
                get a producer and a demux */
                if ((pcc->pcons != NULL) && (pcc->state == XC_PENDING))
                {
                    status = XCAllocateProducerDemux(pcc);
                }

                /* If it is not yet established, try to create the xconnection without
                any of the previously configured resources */
                if (pcc->state == XC_PENDING)
                {
                    status = XCAllocateProdDemuxCons(pcc);
                }
            }

            /* If the pending xconnection is now totally configured */
            if (pcc->state == XC_CONFIGURED)
            {

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
                /*Xconnection ahs moved to configured from Pending*/
                SetXconnStateToHNSM(pcc->xconnection, HNSM_XCONN_CONFIGURED);
#endif

                status = OK;    /* the xconnection was esablished */

                /* Check if there were some resources previously configured
                by the just established xconnection and free them if they were
                not used in the final configuration */
                if ((old_pcons != NULL) && (old_pcons != pcc->pcons))
                {
                    if(OK == RESGetConsumerClass(old_pcons->cons_device.dev_type, &cons_class))
                    {
                        cons_class->end(old_pcons);
                    }
                }
                if ((old_pprod != NULL) && (old_pprod != pcc->pprod))
                {
                    /* find out the index of the xconnection in case the producer is being shared */
                    if (XCGetSharedProducerIndex (old_pprod->pcc[NOT_SHARED_INDEX], &producer_xconn_index) == OK)
                    {
                        (*old_pprod->end)(old_pprod, producer_xconn_index);
                    }
                }
            }
        }

        /* CQ1291363 - [LIVE]- Subtitle language changes when ethernet connection is removed & reconnected */
        /*[ULive01477257] CLONE of 1473627: [SK7019] Audio is not consistent with highlighted cell on Mosaic service after re-insert signal feed.*/
        if(pcc->state == XC_CONFIGURED)
        {
            /* To reset the each component specific information while creating the any type of new xconnection successfully */
            ResetAllComponents(pcc);
        }

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        /* If there are any new XCONs waiting on this XCON to be configured,
         * then resume configuration of the waiting XCON. */
        if(pcc->state == XC_CONFIGURED)
        {
            ResumeXconsWaitingOnGivenXcon(pcc->xconnection, FALSE /* XCON not destroyed */);
        }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCSendEventFromProducer
 *  Description   : This function should be called to send an event
 *                    from a function which can be called when the
 *                    process of establishment of the xconnection is not
 *                    finished.
 *                    The function checks the status of the producer and if
 *                    it is assigned to an active xconnection, the event is sent
 *                    straight forward. Otherwise the event is stored and it will be
 *                    sent later when the xconnection totally configured.
 *                    This cannot be used if the event has to be processed
 *                    inmediatelly (sync).
 *
 *  Parameters    : Same parameters as OSQEasyPostDlyLoop plus xconnection
 *  Changes       : event_buffer in XC_PRODUCER
 *  Returns       :
 *        OK: if events were sent/stored properly.
 *        NOT_OK: if some problem sending/storing events.
 *
 ******************************************************************************/
STATUS XCSendEventFromProducer(XCONNECTION xconnection,
                               void *payload,
                               UBYTE payload_size,
                               OS_EVENT *pevent,
                               UBYTE source_id,
                               UBYTE dest_id,
                               ULONG msg_ev,
                               USHORT delay,
                               USHORT attempts)
{
    UBYTE indx = 0xFF;    /* invalid indx */
    CORE_CONNECTION *pcc;
    STATUS status = OK;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if (pcc->state < XC_CONFIGURED)    /* xconn still not active */
        {
            /* Get the indx in the array of events in producer */
            switch(msg_ev)
            {
#ifdef ENABLE_NWFILE_PLAYBACK
                case DBM_EV_NWF_PLBK_NEW_TRANSPORT_STREAM:
                    indx = INDEX_NEW_TRANSPORT_STREAM;
                    break;
#endif /*ENABLE_NWFILE_PLAYBACK*/
                case DBM_EV_NEW_TRANSPORT_STREAM:
                    indx = INDEX_NEW_TRANSPORT_STREAM;
                    break;
                case DBM_EV_NEW_PLAYBACK_PMT:
                    indx = INDEX_DBM_NEW_PLAYBACK_PMT;
                    break;
                case DBM_EV_NEW_TS_STATUS:
                    indx = INDEX_NEW_TS_STATUS;
                    break;
                case SVM_EV_NEW_PLAYBACK_PMT:
                    indx = INDEX_SVM_NEW_PLAYBACK_PMT;
                    break;
                case EV_SERVICE_STATUS:
                    indx = INDEX_SERVICE_STATUS;
                    break;
                default:
                    /* we shouldn't reach this point */
                    status = NOT_OK;
                    break;
            }

            if (indx != 0xFF)
            {
                XCGetLock();
                /* Store the message in the producer to be sent later as soon as
                the xconnection changes from pending to active. If the event existed
                already, it it over-written */
                pcc->event_buffer[indx].msg_ev = msg_ev;
                pcc->event_buffer[indx].payload_size = payload_size;
                pcc->event_buffer[indx].pevent = pevent;
                pcc->event_buffer[indx].source_id = source_id;
                pcc->event_buffer[indx].dest_id = dest_id;
                pcc->event_buffer[indx].delay = delay;
                pcc->event_buffer[indx].attempts = attempts;
                memcpy(&pcc->event_buffer[indx].payload, payload, payload_size);
                XCFreeLock();
            }
        }

        /* producer assigned to an active xconn ->
        the event can be transmited straight forward */
        else
        {
            status = OSQEasyPostDlyLoop(payload, payload_size, pevent,
                source_id, dest_id, msg_ev,
                delay, attempts);
        }
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCSendPendingProducerEvents
 *  Description   : Send the producer events stored in given xconn.
 *
 *  Parameters    :
 *        CORE_CONNECTION *: pointer to the xconn structure
 *  Changes       : given producer
 *  Returns       : none
 *
 ******************************************************************************/
static void XCSendPendingProducerEvents(CORE_CONNECTION *pcc)
{
    UBYTE indx;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    /* If the producer is a frontend and we have already received from the drivers
    that the frontend is not locked, we also have to notify the PSC */
    if ((pcc->notify_client) &&
        ((pcc->src_cfg.type.event.tag & 0xF0) == XLOCATOR_TYPE_EVENT_DVB_SI) &&
        (pcc->event_buffer[INDEX_NEW_TS_STATUS].msg_ev != EV_NONE) &&
        (pcc->event_buffer[INDEX_NEW_TS_STATUS].payload.frontend.service_status.status == SS_NO_SIGNAL_LOCK)
        )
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
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCSendPendingProducerEvents", "Notify (conn) error tune failed %d", pcc->xconnection));
    }

    /* Careful, this has to be in this order (i=0 to i=PRODUCER_MAX_INIT_EVENTS-1)
    due to the indx logic in the buffer.
    It should be studied every time we want to add a new
    event to be processed in this way */
    for (indx=0; indx<PRODUCER_MAX_INIT_EVENTS; indx++)
    {
        if (pcc->event_buffer[indx].msg_ev != EV_NONE)
        {
            OSQEasyPostDlyLoop(
                &pcc->event_buffer[indx].payload,
                pcc->event_buffer[indx].payload_size,
                pcc->event_buffer[indx].pevent,
                pcc->event_buffer[indx].source_id,
                pcc->event_buffer[indx].dest_id,
                pcc->event_buffer[indx].msg_ev,
                pcc->event_buffer[indx].delay,
                pcc->event_buffer[indx].attempts);

            /* Clear event */
            XCGetLock();
            pcc->event_buffer[indx].msg_ev = EV_NONE;
            XCFreeLock();

        }
    }
}


/*******************************************************************************
 *
 *  Function Name : XCSendEventsOnCreation
 *  Description   : If the producer of the given xconnection is
 *        a front-end, send event to DBM.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to the created xconnection.
 *  Changes       : None.
 *  Returns       :
 *        OK: if events were sent properly.
 *        NOT_OK: if some problem sending events (problem with RTOS).
 *
 ******************************************************************************/
static STATUS XCSendEventsOnCreation(CORE_CONNECTION *pcc)
{
    DBM_PL_XCONNECTION_INFORMATION payload_dbm_notification;
    DBM_PL_PLAYBACK_INFORMATION        pl_dbm_playback;
    STATUS status = OK;
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCSendEventsOnCreation","XCONN_DBG - at[%u] XCSendEventsOnCreation xconn %d", OSTimeGet(), pcc->xconnection ));

    /* CQ981890 */
    /* In case we dont get a PMT for a service whose advance overriden information was stored, we will
       explicitly reset the advance overriden information to default before destroying the xconnection.
       So inorder to maintain a validation check while resetting the advance overriden information we are using
       Xconnection number. From here we are updating the xconnection value to advance override language structure */
    SetXconnectionToAdvanceOverrideLanguageInfo(pcc->xconnection);

    /* Things to do oly if producer is a front-end. We use the XLOCATOR tag
    to make this function work with every kind of frontend */
    if (((pcc->src_cfg.type.event.tag & 0xF0) == XLOCATOR_TYPE_EVENT_DVB_SI) ||
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
        ((pcc->src_cfg.type.event.tag & 0xF0) == XLOCATOR_TYPE_IP_PROGRAM)
#else
        ((pcc->src_cfg.type.event.tag & 0xF0) == XLOCATOR_TYPE_IP_VOD)
#endif
       )
    {
        /* Create payload and send event to DBM */
        payload_dbm_notification.xconnection = pcc->xconnection;

        /* In every situations, we are going to have an xconnection running with
        a front-end involved; and NULL-consumer is using to Keep global PSI tables only
        if it is the only one xconnection running with a front-end as a producer */
        payload_dbm_notification.common_tables_xconnection =
            XCGetXConnectionGlobalSiTables(XCONNECTION_INVALID);

        /* Send also demux number to avoid locking CORE_CONNECTION
        to know that from DB Manager */
        payload_dbm_notification.demux_no = pcc->pdemux->demux_device.dev_no;
        payload_dbm_notification.is_xconn_in_satcr_mode = FALSE;

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            if((((XC_RECONFIG_CONFIGURED == pcc->is_xcon_reconfig) && (PDT_SATFRONTEND == pcc->xc_reconfig_prod_dev_type)) ||
                ((XC_RECONFIG_CONFIGURED != pcc->is_xcon_reconfig) && (PDT_SATFRONTEND == pcc->pprod->selected_fe))) &&
                (SWITCH_MODE_SATCR == GetDiSEqCSwitchMode()))
#else
            if((PDT_SATFRONTEND == pcc->pprod->selected_fe) &&
                ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())|| (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode())))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
            {
                payload_dbm_notification.is_xconn_in_satcr_mode = TRUE;
            }

        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCSendEventsOnCreation","XCONN_DBG - at[%u] XCSendEventsOnCreation is_xconn_in_satcr_mode %d", OSTimeGet(), payload_dbm_notification.is_xconn_in_satcr_mode ));

         /* Adding TS details  as it has to be updated with DBM */
        payload_dbm_notification.tsref.transport_stream_id = ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.transport_stream_id;
        payload_dbm_notification.tsref.original_network_id = ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.original_network_id;
        payload_dbm_notification.tsref.valid = ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.tsref_valid;
        payload_dbm_notification.service_id = XCGetServiceId(pcc);

        /* This event is sent when core_connections structures are locked but
        we are not using DlySync so the DBM doesn't have to process this
        event instantaneously */
        /* CQ1291112 */
#ifdef CORE_CONFIG_TABLE_ARRAY
        payload_dbm_notification.table_param.table_array_ptr = pcc->table_param.table_array_ptr;
        payload_dbm_notification.table_param.table_array_size = pcc->table_param.table_array_size;
#endif

        if (OSQEasyPostDlyLoop(&payload_dbm_notification,
                sizeof(DBM_PL_XCONNECTION_INFORMATION),    DBM_EV_QUEUE, SVM_TASK,
                DBM_TASK, DBM_EV_XCONNECTION_CREATED, 1, 0) != OK)
        {
            status = NOT_OK;
        }
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        if(pcc->is_xcon_reconfig == XC_RECONFIG_TRIGGERED)
        {
            /* Release the XTV trigger which desched the pf for RB or Rec xconn and the new trigger will be initiated by xtv after reconfig success*/
            TrgXconnDestroyed(pcc->xconnection);
        }
#endif

#ifdef ENABLE_MHSI_SUPPORT
        SVM_MHSI_UpdateCommonXConnection(payload_dbm_notification.common_tables_xconnection);
#endif
#ifdef ENABLE_MHC_SDLM_CLIENT
        SVM_SDLM_UpdateCommonXConnection(payload_dbm_notification.common_tables_xconnection);
#endif

#ifdef ENABLE_ENC_SUPPORT
        SVM_ENC_UpdateCommonXConnection(payload_dbm_notification.common_tables_xconnection);
#endif
#ifdef ENABLE_FEATURE_IBSI_RMD
        SVM_RMD_UpdateCommonXConnection(payload_dbm_notification.common_tables_xconnection);
#endif

#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
        SVM_IpcSwDld_ConnectionUpdate(pcc->xconnection,NULL_CREATED,UPDATE_REASON_NONE);
#endif
        /* Send the events stored in the frontend before this point */
        XCSendPendingProducerEvents(pcc);

        /* CQ687065: For Null consumer or tuning monitoring xconnection, Core is not supposed to post the
           TS unavailable notification to application; which would wrongly throw error OSD. This can happen
           on boot up since tsref_valid being false, cause LocateService() to return NEW_TS_UNAVAILABLE. */
        if ((pcc->state > XC_PENDING) &&
            (!((pcc->conn_type == XCONNTYPE_NULL_CONSUMER) || (pcc->conn_type == XCONNTYPE_TUNING_MONITORING))))
        {
            /* Configure service */
            XCFrontendSelectService(pcc);

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
        /* To avoid multiple triggers of XCFrontendSelectService after signal locked,
         * we enable config_service_requested flag and set it to true after XCFrontendSelectService
         * is triggered before signal locked.
         */
#ifdef ENABLE_PMT_CACHING_SUPPORT
            pcc->config_service_requested = XTRUE;
#endif
/* END_IRIS_LIVE_PMT_CACHE */

        }
    }
    else if (pcc->pprod->selected_fe == PDT_FILE)
    {
        if(((XCONNTYPE)XCONNTYPE_PLAYBACK == pcc->conn_type)
        || ((XCONNTYPE)XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK == pcc->conn_type)
        || ((XCONNTYPE)XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE == pcc->conn_type))
        {
            /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
            pl_dbm_playback.demux_no = pcc->pdemux->demux_device.dev_no;
            pl_dbm_playback.xconnection = pcc->xconnection;

            /* This event is sent when core_connections structures are locked but
            we are not using DlySync so the DBM doesn't have to process this
            event instantaneously */
            if (OSQEasyPostDlyLoop(&pl_dbm_playback,
                    sizeof(DBM_PL_PLAYBACK_INFORMATION),
                    DBM_EV_QUEUE,
                    SVM_TASK,
                    DBM_TASK,
                    DBM_EV_PLAYBACK_INFORMATION,
                    1,
                    0) != OK)
            {
                status = NOT_OK;
            }

        }
        /* Send the events stored in the file before this point */
        XCSendPendingProducerEvents(pcc);
    }

    /* Notify Creation to Application */
    XCNotifyXconnStatusToApp(pcc, XCONNSTATUS_CREATED);

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
    XCXconnStatusDebug();
#endif

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCPendingXConnection
 *  Description   : Check if the xconnection can be pending and try to allocate
 *        and initialise as many resources as posible (producer and consumer).
 *        If xconnection cannot be pending, it frees the slot in xc_core_connection.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to the xconn structure.
 *  Changes       : arrays of xconn, producers and consumers.
 *  Returns       :
 *        OK: if xconnection is now pending.
 *        CANNOT_BE_PENDING: if the XTV restrictions don't allow this conn to be pending
 *        NOT_OK: if some problem initialising resources.
 *
 ******************************************************************************/
static STATUS XCPendingXConnection(CORE_CONNECTION *pcc)
{
    STATUS status = CANNOT_BE_PENDING;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCPendingXConnection","XCONN_DBG - at[%u] XCPendingXConnection xconn %d", OSTimeGet(), pcc->xconnection));
    /* Check if the requested xconnection is allowed to be pending */
#ifdef ENABLE_USB_FRONTEND_SUPPORT /*CQ2386806*/
    if (XCCheckIfPendingXConnIsAllowedWithUSBFESupport(&pcc->src_cfg, &pcc->dest_cfg, pcc->conn_type) == OK)
#else
    if (XCCheckIfPendingXConnIsAllowed(&pcc->src_cfg, &pcc->dest_cfg, pcc->conn_type) == OK)
#endif
    {
        status = XCAllocateAsManyResources(pcc);
    }
    else
    {
        /* Free xconnection structure */
        XCGetLock();
        pcc->state = XC_AVAILABLE;
        XCFreeLock();
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCAllocateProdDemuxCons
 *  Description   : Try to allocate the resources to establish the xconnection
 *        First, it tries to do that using the available resources. If this is
 *        not possible, it tries to do that using also the resources configured
 *        by some pending xconnection, extracting those resources from the pending
 *        xconnection and updating its structure and pending counters.
 *        Finally, if all the resources are available, they are initialised.
 *        In case of some error initialising resources, the resources are unallocated
 *        and the xconnection is also freed.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to the xconnection structure.
 *  Changes       : xconn, producer, demux and consumer arrays.
 *  Returns       :
 *        NO_RESOURCE_AVAILABLE: if to there are not all resources we need.
 *        OK: all the resources were allocated and initialised.
 *        NOT_OK: unexpected problem initialising resources.
 *
 ******************************************************************************/
static STATUS XCAllocateProdDemuxCons(CORE_CONNECTION *pcc)
{
    CONSUMER_CLASS *cons_class;
    CORE_CONNECTION *pcc_old;
    BOOLEAN configured;
    DEVICE_NO cons_dev_no = INVALID_DEVICE;
    CORE_DEVICE_STATE cons_availability;
    PRODUCER_DEV_TYPE prod_dev_type;
    STATUS status = NO_RESOURCE_AVAILABLE;
    CONSUMER_DEV_TYPE cons_dev_type;
    CONN_PATH  conn_path;
    BOOLEAN dai_live_service = FALSE;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateProdDemuxCons","XCONN_DBG - at[%u] XCAllocateProdDemuxCons xconn %d", OSTimeGet(), pcc->xconnection ));

    /* Try to get the consumer and if it is available or configured by
    a pending xconnection, the device number.
    In case of decoder, the device_id is in the XLOCATOR and only this device can
    be used (no dynamic allocation). In case of NULL-consumer and record-file, every
    items have the same connectivity so the posibility of establish an xconnection
    has to be checked only with one of them. */
    cons_availability = XCGetConsumerAvailability(pcc, &cons_dev_no, &cons_dev_type);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateProdDemuxCons","cons_availability=%d", cons_availability));

    if (cons_availability == DEVICE_ALLOCATED)
    {
        return(NO_RESOURCE_AVAILABLE);
    }

    XCGetDeviceTypeFromXLocator(&pcc->src_cfg, &prod_dev_type);

    conn_path.cons_no = cons_dev_no;

    /* BEGIN_IRIS_LIVE_SWTSP */
    /* PURPOSE: For LIVE via SWTSP, select CORE MAIN DEMUX with RECORD/REMUX support */
#ifdef IRIS_LIVE_SWTSP
    if (XCIsLiveSubstitutionAvailable(pcc->xconnection))
    {
        /* CAUTION: We do not actually use file consumer so we query with '0'
         * for cons_no since we will always atleast one file consumer. */
        cons_dev_type = CDT_FILE;
        conn_path.cons_no = 0;
    }
#endif
    /* END_IRIS_LIVE_SWTSP */

#ifdef FEATURE_DAI_SDK_SWTSP
    dai_live_service = XCIsLiveSubstitutionAvailable(pcc->xconnection);
#endif /* FEATURE_DAI_SDK_SWTSP */


#ifdef ENABLE_USBCAM_SUPPORT
    if((pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) && (pcc->dev_no_usbcam == INVALID_DEVICE_NUM))
    {
        status = RESGetUsbCamUnallocatedDemux(&pcc->dev_no_usbcam);
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateProdDemuxCons",
                "XCONNTYPE_USBCAM_LIVE_VIEWING  pcc->dev_no_usbcam %d", pcc->dev_no_usbcam));
        if(status == OK)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateProdDemuxCons",
                "RESGetUsbCamUnallocatedDemux  status %d", status));
        }
        else
        {
            return(NO_RESOURCE_AVAILABLE);
        }
    }
#endif

    /* Get connection array from resource manager - store device type in CORE_CONNECTION */
    status = RESGetProducerDemux(   DEVICE_UNALLOCATED,
                            prod_dev_type,
                            cons_dev_type,
                            dai_live_service,
                            &conn_path );

    if(OK != status)
    {
        /* Get connection array from resource manager - store device type in CORE_CONNECTION */
        status = RESGetProducerDemux(DEVICE_CONFIGURED,
                                prod_dev_type,
                                cons_dev_type,
                                dai_live_service,
                                &conn_path );
    }

    if(OK == status)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"XCAllocateProdDemuxCons", "Alloc PDC => %d -> %d -> %d", conn_path.producer_no,conn_path.demux_no,conn_path.cons_no));

        XCGetLock();
        /* This xconnection could be pending without any resource assigned */
        if (pcc->state == XC_PENDING)
        {
            /* Decrease pending xconn counter in this producer */
            XCSubPendingProducer(&pcc->src_cfg, prod_dev_type);

            /* Decrease pending xconn counter in this consumer */
            XCSubPendingConsumer(&pcc->dest_cfg);
        }

        /* Get producer and update backpointer */
        XCGetProducer(&pcc->src_cfg, conn_path.producer_no, prod_dev_type, pcc, &configured, &pcc_old);
        if (configured)
        {
            pcc_old->pprod = NULL;    /* Extract resource from previous xconnection */
            XCAddPendingProducer(&pcc->src_cfg, prod_dev_type);    /* Update pending counters */
            (*pcc->pprod->end)(pcc->pprod, NOT_SHARED_INDEX);    /* End resource */
        }
        pcc->pprod->pcc[NOT_SHARED_INDEX] = pcc;
        ((XC_PRODUCER *)pcc->pprod)->selected_fe  = prod_dev_type;

        {
            /* Get Demux */
            XCGetDemux(conn_path.demux_no, pcc);
        }

        /* Get consumer and check if it was configured*/
        XCGetConsumer(&pcc->dest_cfg, conn_path.cons_no, pcc, &configured, &pcc_old);

        if (configured)
        {
            pcc_old->pcons = NULL;    /* Extract resource from previous xconnection */
            XCAddPendingConsumer(&pcc->dest_cfg);    /* Add pending counters */
            if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
            {
                cons_class->end(pcc->pcons);
            }
        }

        XCFreeLock();
        /* Initialise resources. Destroy xconnection if any resource
        was not correctly initialised */
         /* CR1273069 */
        status = InitXConnResources(pcc);
    }
    else
    {
        status = NO_RESOURCE_AVAILABLE;
    }

    return (status);

}

/*******************************************************************************
 *
 *  Function Name : InitXConnResources
 *  Description   : Initialise the resources allocated by the xconnection
 *        given as a parameter. It checks if the resources are really allocated
 *        or if they are NULL; so this function can also be called to initialise
 *        resources in pending xconnections.If there are any problems initialisating
 *        a resource, the resources are freed and the xconnection is unallocated.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to the xconn structure.
 *  Changes       : None.
 *  Returns        :
 *        OK: if resources initialised properly.
 *        NOT_OK: if some resource was not correctly initialised.
 *
 ******************************************************************************/
static STATUS InitXConnResources (CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_MHC_SUPPORT
    int client_index;
#endif
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif
    /* Initialise resources. Destroy xconnection if any resource
    was not correctly initialised */
    status = XCInitXConnResources(pcc);

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "InitXConnResources",
                    "XCInitXConnResources status = %d",
                    status));

    if ( ( status == OK ) ||
         ( status == PARAMETER_ERROR ) ||
         ( status == HARDWARE_RESTRICTION ) )
    {
        XCAllocateResources(pcc);
        /* Set this as totally configured */
        XCGetLock();
        pcc->state = XC_CONFIGURED;
        XCFreeLock();

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Initialises xconn resources */
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "InitXConnResources",
                        "InitXConnResources state = XC_CONFIGURED"));
#ifdef ENABLE_MHC_SUPPORT

        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_OKAY_CONFIGURED);
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_OKAY_CONFIGURED);
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "InitXConnResources","xconn_notify_connected is NULL"));
        }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef ENABLE_DAI_SDK_SESSION
        if((f_dai_session_callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
        {
            data.xconn = pcc->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CONFIGURED, data);
        }
#endif

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To handle device configuration after DemuxRoute */
#ifdef IRIS_LIVE
        XCON_IRIS_HandleConfigured(pcc);
#endif
        /* END_IRIS_LIVE */

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        SetXconnStateToHNSM(pcc->xconnection, HNSM_XCONN_CONFIGURED);
#endif
#ifdef ENABLE_MEDIA_GATEWAY
        if((XCONNTYPE_LIVE_TO_VERTICAL_DEVICE == pcc->conn_type)||
           (XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE == pcc->conn_type)||
           (XCONNTYPE_PLAY_DRM_TO_NETWORK == pcc->conn_type)||
           (XCONNTYPE_PLAY_TO_VERTICAL_DEVICE == pcc->conn_type))
        {
            (void)SetStreamingXconnection(pcc->xconnection);
        }
#endif /* ENABLE_MEDIA_GATEWAY */

        (void)XCConfigureDrmLicense(pcc);

    }
    else
    {
#ifdef ENABLE_USB_FRONTEND_SUPPORT    /*CQ 01121241*/
        if (status != HDISHIM_ERR_FRONTEND_NOT_AVAILABLE)
#endif
        {
            /* Destroy xconnection */
#ifdef VG_SESSION_SUPPORT
            VGSS_CloseVGSession(pcc);
#endif /* VG_SESSION_SUPPORT */
            XCFreeXConnResources(pcc);
            XCHandleXconnDestroyed(pcc);

            /*ULive01715354*/
            /* Whatever happens we notify the PSC of disconnecting the X connection */
            /*This is requiored because XMW_CONN_FreeConn is called from PSC context so if SVM task itself
            destroys xconneciton and in the meantime PSC calls XMW_CONN_FreeConn, PSC will keep waiting for the
            xconn ddestroy notification adn system will hang.*/
            if (pcc->notify_client != (UBYTE)FALSE)
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected))
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected)(pcc->xconnection, XCONN_DISCONNECT_RESULT_OKAY);
                    }
                }
#else
                if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_disconnected))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitXConnResources", "X48_CONN_Notify_Disconnected for xconn:[%d] Called",
                        pcc->xconnection));

                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_disconnected)(pcc->xconnection, XCONN_DISCONNECT_RESULT_OKAY);
                }
#endif
            }

            XCGetLock();
            pcc->state = XC_AVAILABLE;
            XCFreeLock();
            status = NOT_OK;
        }
    }
    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : XCInitXConnResources
 *  Description   : Initialise the resources allocated by the xconnection
 *        given as a parameter. If checks if the resources are really allocated
 *        or if they are NULL; so this function can also be called to initialise
 *        resources in pending xconnections.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to the xconn structure.
 *  Changes       : None.
 *  Returns        :
 *        OK: if resources initialised properly.
 *        NOT_OK: if some resource was not correctly initialised.
 *
 ******************************************************************************/
static STATUS XCInitXConnResources(CORE_CONNECTION *pcc)
{
    CONSUMER_CLASS *cons_class = NULL;
    DEMUX_CLASS *demux_class = NULL;
    STATUS status_prod = OK;
    STATUS status_demux = OK;
    STATUS status_cons = OK;
    UBYTE producer_xconn_index = 0;
    UBYTE demux_xconn_index = 0;
#ifdef VG_SESSION_SUPPORT
    BOOLEAN drm_protected = FALSE;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCInitXConnResources","XCONN_DBG - at[%u] XCInitXConnResources xconn %d", OSTimeGet(), pcc->xconnection));

    if(NULL != pcc->pprod)
    {
        /* find out the index of the xconnection in case the producer is being shared */
        if (XCGetSharedProducerIndex (pcc, &producer_xconn_index) == OK)
        {
            status_prod = (*(pcc->pprod->config_before_demux_init))(pcc->pprod, producer_xconn_index);
        }
    }

    if ((pcc->pcons != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        && (pcc->is_xcon_reconfig != XC_RECONFIG_TRIGGERED)
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
        )
    {
        if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
        {
            cons_class->config(pcc->pcons);
        }
    }
    /*For XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE VG session is created later*/
    if(pcc->conn_type != XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
    {
#ifdef VG_SESSION_SUPPORT
#ifdef ENABLE_PVR_WITH_DRM
        if((XCONNTYPE_PLAYBACK == pcc->conn_type)||
        (XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK == pcc->conn_type) ||
           (XCONNTYPE_PLAY_DRM_TO_NETWORK == pcc->conn_type) ||
           (XCONNTYPE_PLAY_TO_VERTICAL_DEVICE == pcc->conn_type) ||
           (XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE == pcc->conn_type) ||
           (XCONNTYPE_SCHEDULED_RECORD == pcc->conn_type))
            {
                drm_protected = XCIsContentDRMProtected(pcc);
            }
            else
#endif
        {
#ifdef ENABLE_DRM_ABR
        drm_protected = VGSS_IsServiceDrmProtected(pcc);
#endif
        }
        /*Open session with VG Session*/
        (void)VGSS_OpenVGSession(pcc, drm_protected);
#endif /*VG_SESSION_SUPPORT*/
    }
    if (pcc->pdemux != NULL)
    {
        /* find out the index of the xconnection in case the demux is being shared */
        if (XCGetSharedDemuxIndex (pcc, &demux_xconn_index) == OK)
        {
        if(OK == RESGetDemuxClass(&demux_class))
        {
            status_demux = demux_class->config(pcc->pdemux, demux_xconn_index);
        }
        }
        /*CQ 01121241*/
        if ((status_demux == OK)
        && (status_prod == OK)
        && (pcc->pprod->config_after_demux_init != NULL))
        {
            status_prod = (*(pcc->pprod->config_after_demux_init))(pcc->pprod, producer_xconn_index);
        }

        if ((status_demux == OK) &&
            ((XCONNTYPE_LIVE_VIEWING == pcc->conn_type) ||
             (XCONNTYPE_VOD_PLAYBACK == pcc->conn_type)
#ifdef ENABLE_USBCAM_SUPPORT
              || (XCONNTYPE_USBCAM_LIVE_VIEWING == pcc->conn_type)
#endif
#ifdef ENABLE_NWFILE_PLAYBACK
              /* GET - IP  CQ1134276 */
              || (XCONNTYPE_NETWORK_FILE_PLAYBACK == pcc->conn_type)
#endif
            )
           )
        {
            UBYTE pmt_timeout = 50;
            /*
             * If we have to wait it should only be for APISelectComponent()
             * Use 0.5 sec timeout.
             */
            PendPMTSemaphore(pmt_timeout);
        }
    }

    if ((status_prod == OK) && (status_cons == OK) && (status_demux == OK))
    {
        return(OK);
    }
    else if ( ( status_prod == PARAMETER_ERROR ) ||
              ( status_prod == HARDWARE_RESTRICTION )
   #ifdef ENABLE_USB_FRONTEND_SUPPORT
              || ( status_prod == HDISHIM_ERR_FRONTEND_NOT_AVAILABLE )
#endif
            )
    {
        return( status_prod );
    }
    else
    {
        return(NOT_OK);
    }
}

#ifdef ENABLE_USB_FRONTEND_SUPPORT
/*******************************************************************************
 *
 *  Function Name : XCResumeXConnection
 *  Description   : This function resumes the xconnection of an external tuner
 *                  that has been reattached.
 *
 *  Parameters    :
 *                  IN : CORE_CONNECTION *pcc: pointer to the xconn structure.
 *                  IN :BOOLEAN tune_frontend : whether frontend tune id required.
 *  Changes       : None.
 *  Returns        :
 *        OK: if resources initialised properly.
 *        NOT_OK: if some resource was not correctly initialised.
 *
 ******************************************************************************/
  STATUS XCResumeXConnection(CORE_CONNECTION *pcc, BOOLEAN tune_frontend)
{
    DEMUX_CLASS *demux_class = NULL;
    STATUS status_prod = OK;
    STATUS status_demux = OK;
    STATUS ret_status = OK;
    UBYTE producer_xconn_index = 0;
    UBYTE demux_xconn_index = 0;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCResumeXConnection","XCONN_DBG - at[%u] XCResumeXConnection xconn %d", OSTimeGet(), pcc->xconnection));

    if(NULL != pcc->pprod)
    {
        /* find out the index of the xconnection in case the producer is being shared */
        if (XCGetSharedProducerIndex (pcc, &producer_xconn_index) == OK)
        {
            status_prod = (*(pcc->pprod->config_before_demux_init))(pcc->pprod, producer_xconn_index);
        }
    }

    if (pcc->pdemux != NULL)
    {
        /* find out the index of the xconnection in case the demux is being shared */
        if (XCGetSharedDemuxIndex (pcc, &demux_xconn_index) == OK)
        {
            if(OK == RESGetDemuxClass(&demux_class))
            {
                status_demux = demux_class->config(pcc->pdemux, demux_xconn_index);
            }
        }

        if ((status_demux == OK)
        && (status_prod == OK))
        {
            XCResumeFrontendConfigAfterDemuxInit(pcc->pprod, producer_xconn_index, tune_frontend);
        }
    }

    if ((status_prod == OK)   && (status_demux == OK))
    {
        ret_status = OK;
    }
    else if ( ( status_prod == PARAMETER_ERROR ) ||
              ( status_prod == HARDWARE_RESTRICTION ) )
    {
        ret_status = status_prod;
    }
    else
    {
        ret_status= NOT_OK;
    }

    return (ret_status);
}

#endif
/*******************************************************************************
 *
 *  Function Name : XCAllocateResources
 *  Description   : Allocate resources previously configured.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to the xconn structure.
 *  Changes       : None.
 *  Returns        : None.
 *
 ******************************************************************************/
void XCAllocateResources(CORE_CONNECTION *pcc)
{
    STATUS status_prod;
    PRODUCER_CLASS *prod_class;
    CONSUMER_CLASS *cons_class;

    status_prod = RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class);
    if(OK == status_prod)
    {
        prod_class->allocate(pcc->pprod);
    }

    if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
    {
        cons_class->allocate(pcc->pcons);
    }
}


/*******************************************************************************
 *
 *  Function Name : XCAllocateAsManyResources
 *  Description   : Allocate as many resources as possible (producer and consumer)
 *        to the pending xconnection given as a parameter. The demux is not
 *        allocated because we need producer and consumer to configure the demux.
 *        Finally, the allocated resources are initialised and set as RES_CONFIGURED.
 *        This means that if this xconnection is established, these resources
 *        don't have to be initialised again.
 *        If there is any problem initialising the resources, the xconnection is
 *        freed.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to the xconn structure.
 *  Changes       : xconn, producer and consumer arrays.
 *  Returns       :
 *        OK: if the available resources were allocated and initialised.
 *        NOT_OK: if there was a problem initialising resources.
 *
 ******************************************************************************/
static STATUS XCAllocateAsManyResources(CORE_CONNECTION *pcc)
{
    DEVICE_NO cons_dev_no = 0;
    BOOLEAN prod_available = FALSE;
    BOOLEAN cons_available = FALSE;
    BOOLEAN configured;
    CORE_CONNECTION *pcc_old;
    PRODUCER_DEV_TYPE prod_dev_type;
    CONSUMER_DEV_TYPE cons_dev_type;
    STATUS status = NOT_OK;
    CONN_PATH  conn_path = {INVALID_DEVICE};
#ifdef ENABLE_MHC_SUPPORT
    int client_index;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateAsManyResources","XCONN_DBG - at[%u] XCAllocateAsManyResources", OSTimeGet() ));


    if(XCGetConsumerAvailability(pcc, &cons_dev_no, &cons_dev_type) == RES_UNALLOCATED)
    {
        cons_available = TRUE;
    }
    XCGetDeviceTypeFromXLocator(&pcc->src_cfg, &prod_dev_type);

    conn_path.cons_no = cons_dev_no;
    status = RESGetProducerForGivenConsumer(DEVICE_UNALLOCATED, prod_dev_type, cons_dev_type, &conn_path);

    XCGetLock();

    if (status == OK) /* ie Producer Available */
    {
        prod_available = TRUE;
        XCGetProducer(&pcc->src_cfg, conn_path.producer_no, prod_dev_type, pcc, &configured, &pcc_old);
        pcc->pprod->pcc[NOT_SHARED_INDEX] = pcc;
        /* store device type in CORE_CONNECTION */
        ((XC_PRODUCER *)pcc->pprod)->selected_fe = prod_dev_type;
    }
    if (cons_available)
    {
        XCGetConsumer(&pcc->dest_cfg, cons_dev_no, pcc, &configured, &pcc_old);
    }


    /* Set xconnection as PENDING */
    pcc->state = XC_PENDING;

    XCFreeLock();

    /* Configure resources */
    status = XCInitXConnResources(pcc);

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCAllocateAsManyResources",
                "XCInitXConnResources status = [%d]", status));

    if ( ( status == OK ) ||
         ( status == PARAMETER_ERROR ) ||
         ( status == HARDWARE_RESTRICTION ) )
    {
        /* Update pending counter of no-allocated resources */
        if (!cons_available)
        {
            XCAddPendingConsumer(&pcc->dest_cfg);
        }
        if (!prod_available)
        {
            XCAddPendingProducer(&pcc->src_cfg, prod_dev_type);
        }

        return( status );
    }
    else
    {
#ifdef ENABLE_USB_FRONTEND_SUPPORT     /*CQ 01121241*/
        if (status != HDISHIM_ERR_FRONTEND_NOT_AVAILABLE)
#endif
        {
            XCFreeXConnResources(pcc);
            XCHandleXconnDestroyed(pcc);

            /*ULive01715354*/
            /* Whatever happens we notify the PSC of disconnecting the X connection */
            if (pcc->notify_client != (UBYTE)FALSE)
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected))
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected)(pcc->xconnection, XCONN_DISCONNECT_RESULT_OKAY);
                    }
                }
#else
                if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_disconnected))
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitXConnResources", "X48_CONN_Notify_Disconnected for xconn:%d Called ", pcc->xconnection));
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_disconnected)(pcc->xconnection, XCONN_DISCONNECT_RESULT_OKAY);
                }
#endif
            }

            XCGetLock();
            pcc->state = XC_AVAILABLE;
            XCFreeLock();
            return(NOT_OK);
        }
    }

    /* Demultiplexer is not allocated because we cannot configure a demux
    until we have all the resources. Demux configuration affects the routing
    of transport stream, so it affects both producers and consumers */
}


/*******************************************************************************
 *
 *  Function Name : XCAllocateConsumer
 *  Description   : Try to connect the pre-configured producer & demux
 *        of an xconnection with an available consumer. If that is possible,
 *        initialise all the resources of the xconnection. The resources that were previously
 *        configured (producer) are initialised again. Their own
 *        initialisation functions detect that they are already initialised and
 *        they do only the actions related to the xconnection completely configured.
 *        If there are any problems initialisating a resource, the resources are
 *        freed and the xconnection is unallocated.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc
 *  Changes       : xconn, consumer and demux arrays.
 *  Returns       :
 *        OK: xconnection was fully configured with demux and consumer
 *        NO_RESOURCE_AVAILABLE: no demux or consumer to connect to pre-configured producer.
 *        NOT_OK: there was a problem initialising a resource.
 *
 ******************************************************************************/
    /* CR 1273069 - IP PVR - Demux Sharing support */
static STATUS XCAllocateConsumer (CORE_CONNECTION *pcc)
{
    CONSUMER_CLASS *cons_class;
    CORE_DEVICE_STATE cons_availability;
    BOOLEAN configured;
    STATUS status = NO_RESOURCE_AVAILABLE;
    CORE_CONNECTION *pcc_old;
    DEVICE_NO cons_dev_no = INVALID_DEVICE;
    CONSUMER_DEV_TYPE cons_dev_type;
    CONN_PATH  conn_path;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateConsumer","XCONN_DBG - at[%u] XCAllocateConsumer xconn %d", OSTimeGet(), pcc->xconnection));
    /*lint -e717*/
    do {

        /* Try to get the consumer and if it is available or configured by
        a pending xconnection, the device number.
        In case of decoder, the device_id is in the XLOCATOR and only this device can
        be used (no dynamic allocation). In case of NULL-consumer and record-file, every
        items have the same connectivity so the posibility of establish an xconnection
        has to be checked only with one of them. */
        cons_availability = XCGetConsumerAvailability(pcc, &cons_dev_no, &cons_dev_type);

        if (cons_availability == DEVICE_ALLOCATED)
        {
            break; /* return RESOURCE NOT AVAILABLE */
        }
        conn_path.demux_no = pcc->pdemux->demux_device.dev_no;
        conn_path.producer_no = pcc->pprod->prod_device.dev_no;
        status = RESGetConsumer(DEVICE_UNALLOCATED,
                        cons_dev_type,
                        &conn_path);
        if(OK != status)
        {
            status = RESGetConsumer(DEVICE_CONFIGURED,
                        cons_dev_type,
                        &conn_path);
        }
        if(status == OK)
        {
          XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateConsumer",
                                                    "Alloc DC => %d -> %d -> %d",
                                                    conn_path.producer_no,conn_path.demux_no,conn_path.cons_no));
            XCGetLock();

            /* Get Consumer */
            XCGetConsumer(&pcc->dest_cfg, conn_path.cons_no, pcc, &configured, &pcc_old);
            if (configured)    /* The consumer was configured by other xconn. */
            {
                pcc_old->pcons = NULL;    /* Extract resource from previous xconnection */
                XCAddPendingConsumer(&pcc->dest_cfg);    /* Update pending counter */
                if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
                {
                    cons_class->end(pcc->pcons);
                }
            }

                /* Decrease pending xconn counter in this consumer */
                XCSubPendingConsumer(&pcc->dest_cfg);

                XCFreeLock();

                /* Initialise resources. Destroy xconnection if any resource
                was not correctly initialised */
                status = InitXConnResources(pcc);
                break;
         }
    }while(FALSE);
        /*lint +e717*/

    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCAllocateDemux
 *  Description   : Try to connect the pre-configured producer and consumer
 *        of an xconnection with an available demux. If that is possible, initialise
 *        all the resources of the xconnection. The resources that were previously
 *        configured (producer and consumer) are initialised again. Their own
 *        initialisation functions detect that they are already initialised and
 *        they do only the actions related to the xconnection fully configured.
 *        If there are any problems initialisating a resource, the resources are
 *        freed and the xconnection is unallocated.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc
 *  Changes       : xconn and demux arrays.
 *  Returns       :
 *        OK: xconnection was fully configured with the demux.
 *        NO_RESOURCE_AVAILABLE: no demux available to connect pre-configured prod. and cons.
 *        NOT_OK: there was a problem initialising a resource.
 *
 ******************************************************************************/
static STATUS XCAllocateDemux(CORE_CONNECTION *pcc)
{
    STATUS status = NO_RESOURCE_AVAILABLE;
    CONSUMER_DEV_TYPE cons_dev_type;
    CONN_PATH  conn_path;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateDemux","XCONN_DBG - at[%u] XCAllocateDemux xconn %d", OSTimeGet(), pcc->xconnection));

#ifdef ENABLE_USBCAM_SUPPORT
    if((pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) && (pcc->dev_no_usbcam == INVALID_DEVICE_NUM))
    {
        status = RESGetUsbCamUnallocatedDemux(&pcc->dev_no_usbcam);
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateDemux",
                "XCONNTYPE_USBCAM_LIVE_VIEWING  pcc->dev_no_usbcam %d", pcc->dev_no_usbcam));
        if(status == OK)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateDemux",
                "RESGetUsbCamUnallocatedDemux  status %d", status));
        }
        else
        {
            return(NO_RESOURCE_AVAILABLE);
        }
    }
#endif

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
    conn_path.cons_no = pcc->pcons->cons_device.dev_no;
    conn_path.producer_no = pcc->pprod->prod_device.dev_no;
    status = RESGetDemux(   DEVICE_UNALLOCATED,
                    pcc->pprod->selected_fe,
                    cons_dev_type,
                    &conn_path );

    /* Get connection array from resource manager */
    if(status == OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateDemux", "Alloc D => %d -> %d -> %d", conn_path.producer_no,conn_path.demux_no,conn_path.cons_no));
        /* Get Demux */
        XCGetDemux(conn_path.demux_no, pcc);

        /* Initialise resources. Destroy xconnection if any resource
        was not correctly initialised */
        /* CR1273069 */
        status = InitXConnResources(pcc);

    }
    else
    {
        status = NO_RESOURCE_AVAILABLE;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : XCAllocateDemuxConsumer
 *  Description   : Try to connect the pre-configured producer
 *        of an xconnection with an available demux and consumer. If that is possible,
 *        initialise all the resources of the xconnection. The resources that were previously
 *        configured (producer) are initialised again. Their own
 *        initialisation functions detect that they are already initialised and
 *        they do only the actions related to the xconnection completely configured.
 *        If there are any problems initialisating a resource, the resources are
 *        freed and the xconnection is unallocated.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc
 *  Changes       : xconn, consumer and demux arrays.
 *  Returns       :
 *        OK: xconnection was fully configured with demux and consumer
 *        NO_RESOURCE_AVAILABLE: no demux or consumer to connect to pre-configured producer.
 *        NOT_OK: there was a problem initialising a resource.
 *
 ******************************************************************************/
  /*CR1273069*/
static STATUS AllocateDemuxConsumer ( CORE_CONNECTION *pcc)
{
    CONSUMER_CLASS *cons_class;
    BOOLEAN configured;
    CORE_CONNECTION *pcc_old;
    STATUS status = NO_RESOURCE_AVAILABLE;
    DEVICE_NO cons_dev_no = INVALID_DEVICE;
    CONSUMER_DEV_TYPE cons_dev_type;
    CONN_PATH  conn_path;
    CORE_DEVICE_STATE cons_availability;


    /* Try to get the consumer and if it is available or configured by
    a pending xconnection, the device number.
    In case of decoder, the device_id is in the XLOCATOR and only this device can
    be used (no dynamic allocation). In case of NULL-consumer and record-file, every
    items have the same connectivity so the posibility of establish an xconnection
    has to be checked only with one of them. */
    cons_availability = XCGetConsumerAvailability(pcc, &cons_dev_no,&cons_dev_type);
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AllocateDemuxConsumer","cons_availability=%d", cons_availability));
    if (cons_availability == DEVICE_ALLOCATED)
    {
        return(NO_RESOURCE_AVAILABLE);
    }
    conn_path.producer_no = pcc->pprod->prod_device.dev_no;
    conn_path.cons_no = cons_dev_no;
    status = RESGetDemux(   DEVICE_UNALLOCATED,
                    pcc->pprod->selected_fe,
                    cons_dev_type,
                    &conn_path );

    if(status == OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AllocateDemuxConsumer", "Alloc DC => %d -> %d -> %d", conn_path.producer_no,conn_path.demux_no,conn_path.cons_no));

        XCGetLock();

        /* Get Demux */
        XCGetDemux(conn_path.demux_no, pcc);

        /* Get Consumer */
        XCGetConsumer(&pcc->dest_cfg, conn_path.cons_no, pcc, &configured, &pcc_old);
        if (configured)    /* The consumer was configured by other xconn. */
        {
            pcc_old->pcons = NULL;    /* Extract resource from previous xconnection */
            XCAddPendingConsumer(&pcc->dest_cfg);    /* Update pending counter */
            if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
            {
                cons_class->end(pcc->pcons);
            }
        }

        /* Decrease pending xconn counter in this consumer */
        XCSubPendingConsumer(&pcc->dest_cfg);

        XCFreeLock();

        /* Initialise resources. Destroy xconnection if any resource
        was not correctly initialised */
        /* CR1273069 */
        status = InitXConnResources(pcc);
    }
    else
    {
        status = NO_RESOURCE_AVAILABLE;
    }

    return (status);

}

/*******************************************************************************
 *
 *  Function Name : XCAllocateDemuxConsumer
 *  Description   : Try to connect the pre-configured producer
 *        of an xconnection with an available demux and consumer. If that is possible,
 *        initialise all the resources of the xconnection. The resources that were previously
 *        configured (producer) are initialised again. Their own
 *        initialisation functions detect that they are already initialised and
 *        they do only the actions related to the xconnection completely configured.
 *        If there are any problems initialisating a resource, the resources are
 *        freed and the xconnection is unallocated.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc
 *  Changes       : xconn, consumer and demux arrays.
 *  Returns       :
 *        OK: xconnection was fully configured with demux and consumer
 *        NO_RESOURCE_AVAILABLE: no demux or consumer to connect to pre-configured producer.
 *        NOT_OK: there was a problem initialising a resource.
 *
 ******************************************************************************/
static STATUS XCAllocateDemuxConsumer(CORE_CONNECTION *pcc)
{
    STATUS status = NO_RESOURCE_AVAILABLE;
#ifdef ENABLE_DEMUX_SHARING    /*CR1273069*/
    CORE_CONNECTION *share_pcc = NULL;
#endif

    XCONN_LEVEL3_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                        "XCAllocateDemuxConsumer","XCONN_DBG - at[%u] XCAllocateDemuxConsumer xconn %d",
                                        OSTimeGet(), pcc->xconnection));

#ifdef ENABLE_USBCAM_SUPPORT
    if((pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) && (pcc->dev_no_usbcam == INVALID_DEVICE_NUM))
    {
        status = RESGetUsbCamUnallocatedDemux(&pcc->dev_no_usbcam);
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateDemuxConsumer",
                "XCONNTYPE_USBCAM_LIVE_VIEWING  pcc->dev_no_usbcam %d", pcc->dev_no_usbcam));
        if(status == OK)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateDemuxConsumer",
                "RESGetUsbCamUnallocatedDemux  status %d", status));
        }
        else
        {
            return(NO_RESOURCE_AVAILABLE);
        }
    }
#endif

#ifdef ENABLE_DEMUX_SHARING
    if ((pcc->existing_xconnection != XCONNECTION_INVALID)
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    && (TRUE == IsMulticastContent(pcc))
#endif
    )
    {
        if (XCGetCoreConnection(pcc->existing_xconnection, &share_pcc)  == OK)
        {
            if(share_pcc->pdemux != NULL)
            {
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(ENABLE_MEDIA_GATEWAY) || defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
                if((share_pcc = XCFindDemuxSharingConnection(pcc, share_pcc) )!= NULL)
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
                {
                    XCAllocateSharingDemux (pcc, share_pcc->pdemux) ;

                    if (pcc->pdemux != NULL)
                    {
                        status = XCAllocateConsumer ( pcc);
                    }
                }
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(ENABLE_MEDIA_GATEWAY) || defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
                else
                {
                    status = AllocateDemuxConsumer (pcc);
                }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
            }
        }
        else
        {
            /*xconnection tried to share the resources is destroyed or not found. */
            status = AllocateDemuxConsumer (pcc);
        }
    }
    else
        status = AllocateDemuxConsumer (pcc);

#else
        status = AllocateDemuxConsumer (pcc);
#endif

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : XCAllocateProducerDemux
 *  Description   : Try to connect the pre-configured consumer
 *        of an xconnection with an available demux and producer. If that is possible,
 *        initialise all the resources of the xconnection. The resources that were previously
 *        configured (consumer) are initialised again. Their own
 *        initialisation functions detect that they are already initialised and
 *        they do only the actions related to the xconnection fully configured.
 *        If there are any problems initialising a resource, the resources are
 *        freed and the xconnection is unallocated.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc
 *  Changes       : xconn, producer and demux arrays.
 *  Returns       :
 *        OK: xconnection was completely configured with demux and producer.
 *        NO_RESOURCE_AVAILABLE: no demux or producer to connect to pre-configured consumer.
 *        NOT_OK: there was a problem initialising a resource.
 *
 ******************************************************************************/
static STATUS XCAllocateProducerDemux(CORE_CONNECTION *pcc)
{
    BOOLEAN configured;
    CORE_CONNECTION *pcc_old;
    PRODUCER_DEV_TYPE prod_dev_type;
    STATUS status = NO_RESOURCE_AVAILABLE;
    CONSUMER_DEV_TYPE cons_dev_type;
    CONN_PATH  conn_path;
    BOOLEAN dai_live_service = FALSE;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateProducerDemux","XCONN_DBG - at[%u] XCAllocateProducerDemux xconn %d", OSTimeGet(), pcc->xconnection));

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        if(pcc->is_xcon_reconfig > XC_RECONFIG_AVAILABLE)
        {
            prod_dev_type = pcc->xc_reconfig_prod_dev_type;
        }
        else
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
        {
            XCGetDeviceTypeFromXLocator(&pcc->src_cfg, &prod_dev_type);
        }
    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
    conn_path.cons_no = pcc->pcons->cons_device.dev_no;

    /* BEGIN_IRIS_LIVE_SWTSP */
    /* PURPOSE: For LIVE via SWTSP, select CORE MAIN DEMUX with RECORD/REMUX support */
#ifdef IRIS_LIVE_SWTSP
    if (XCIsLiveSubstitutionAvailable(pcc->xconnection))
    {
        /* CAUTION: We do not actually use file consumer so we query with '0'
         * for cons_no since we will always atleast one file consumer. */
        cons_dev_type = CDT_FILE;
        conn_path.cons_no = 0;
    }
#endif
    /* END_IRIS_LIVE_SWTSP */

#ifdef FEATURE_DAI_SDK_SWTSP
    dai_live_service = XCIsLiveSubstitutionAvailable(pcc->xconnection);
#endif /* FEATURE_DAI_SDK_SWTSP */

#ifdef ENABLE_USBCAM_SUPPORT
    if((pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) && (pcc->dev_no_usbcam == INVALID_DEVICE_NUM))
    {
        status = RESGetUsbCamUnallocatedDemux(&pcc->dev_no_usbcam);
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateProdDemuxCons",
                "XCONNTYPE_USBCAM_LIVE_VIEWING  pcc->dev_no_usbcam %d", pcc->dev_no_usbcam));
        if(status == OK)
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateProdDemuxCons",
                "RESGetUsbCamUnallocatedDemux  status %d", status));
        }
        else
        {
            return(NO_RESOURCE_AVAILABLE);
        }
    }
#endif

    status = RESGetProducerDemux(DEVICE_UNALLOCATED,
                        prod_dev_type,
                        cons_dev_type,
                        dai_live_service,
                        &conn_path);
    if(OK != status)
    {
        status = RESGetProducerDemux(DEVICE_CONFIGURED,
                            prod_dev_type,
                            cons_dev_type,
                            dai_live_service,
                            &conn_path);
    }

    if(status == OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCAllocateProducerDemux", "Alloc PD => %d -> %d -> %d", conn_path.producer_no,conn_path.demux_no,conn_path.cons_no));

        /* Get Demux */
        XCGetDemux(conn_path.demux_no, pcc);

        /* Get Producer */
        XCGetProducer(&pcc->src_cfg, conn_path.producer_no, prod_dev_type, pcc, &configured, &pcc_old);
        if (configured)    /* The producer was configured by other xconn. */
        {
            pcc_old->pprod = NULL;    /* Extract resource from previous xconnection */
            XCAddPendingProducer(&pcc->src_cfg, prod_dev_type);    /* Update pending counters */
            (*pcc->pprod->end)(pcc->pprod, NOT_SHARED_INDEX);    /* End resource */
        }

        /* Store device type in CORE_CONNECTION */
        ((XC_PRODUCER *)pcc->pprod)->selected_fe = prod_dev_type;

        /* Update producer backpointer */
        pcc->pprod->pcc[NOT_SHARED_INDEX] = pcc;


        /* Decrease pending xconn counter in that producer */
        XCSubPendingProducer(&pcc->src_cfg, prod_dev_type);

        XCFreeLock();

        /* CR1273069 */
        status = InitXConnResources (pcc);
    }
    else
    {
        status = NO_RESOURCE_AVAILABLE;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ActionCheckPendingXConnections
 *  Description   : This action-function is activated when an xconnection is
 *        destroyed because some of the resources that are freed can be used to establish
 *        a pending xconnection or to improve the situation of a pending xconnection
 *        configuring some resource.
 *        This is done via an action function, not directly, because we want to split
 *        the algorithm of Destruction-CheckPending-Creation-CheckNull-Destruction...
 *        This is better to debug and understand the software.
 *
 *  Parameters    : void * payload. Not used.
 *  Changes       : xconn, demux, prod and consumer arrays.
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
STATUS ActionCheckPendingXConnections(void * payload)
{
    ULONG i;
    CORE_CONNECTION *pcc;
    XCONNECTION ref_xconn = XCONNECTION_INVALID;
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCheckPendingXConnections","XCONN_DBG - at[%u] ActionCheckPendingXConnections", OSTimeGet() ));

    payload = payload; /*To remove Lint warning 715*/
    /* Check all the pending CORE_CONNECTION items in the array
    and check if some of them can be established */
    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if (xc_core_connections[i].state == XC_PENDING)
        {
            pcc = &xc_core_connections[i];

            XCEstablishXConnection(pcc);
            if (pcc->state == XC_CONFIGURED)    /* If it was established */
            {
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
                UpdateReconfigureState(pcc);    /* update the reconfig state */
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */

                /* Notification to PSC will be done later when first PMT arrives */
                /* Send events to DBM, etc... */
                XCSendEventsOnCreation(pcc);

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
                if((XCONNECTION_INVALID == pcc->existing_xconnection) && /* Get Secondary xconn which is valid */
                    (pcc->is_xcon_reconfig == XC_RECONFIG_CONFIGURED))
                {
                    CheckAndTriggerReconfigure(pcc, XC_RECONFIG_AVAILABLE);
                }
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
            }
        }
    }

    /* Check if NULL-consumer has to be created or destroyed */
    XCCheckNullConsumer(&ref_xconn);

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : GetUniqueXConnection
 *  Description   : Returns a unique xconnection number. Check if the number is
 *        being used in xconnection array and use the global variable
 *        xc_seed_xconnection to return a new value every time.
 *
 *  Parameters    : void
 *  Changes       : xc_seed_xconnection.
 *  Returns       : XCONNECTION
 *
 ******************************************************************************/
static XCONNECTION GetUniqueXConnection(void)
{
    XCONNECTION xconnection;
    USHORT i;

    if (xc_seed_xconnection == MAX_XCONNECTION_NUMBER) /* CQ 01121241 :wrap around xconn number if it reached the limit(unlikely)*/
    {
        xc_seed_xconnection = XCONNECTION_INVALID;
    }
    if (xc_seed_xconnection == XCONNECTION_INVALID) /* avoid xconnection number reserved for invalid values */
    {
        xc_seed_xconnection += 2;    /* jump two reserved values */
    }

    /* make sure seedxconn value is not already in use - extra safety check */
    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state != XC_AVAILABLE) &&
            (xc_core_connections[i].xconnection == xc_seed_xconnection))
        {
            xc_seed_xconnection++;
            if (xc_seed_xconnection == XCONNECTION_INVALID)
            {
                xc_seed_xconnection += 2;    /* jump two reserved values */
            }
        }
    }

    xconnection = xc_seed_xconnection;

    xc_seed_xconnection++;        /* Increase global seed */

    return(xconnection);
}


/*********************************************************************
 * Function: ActionFreeXConnection
 *
 * Description: Called from the PSC task to free xconnection.
 *
 * Parameters:  IN   *payload with xconnection
 * Changes: consumer and producer objects.
 * Returns:
 *        OK: always.
 *********************************************************************/
STATUS ActionFreeXConnection(void *payload)
{
    XCONNECTION xconnection = ((SVM_PL_FREE_XCONNECTION *)payload)->xconnection;
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;

    XCONNTYPE   xconn_type;

#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

    XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"ActionFreeXConnection","CCA conn %d", xconnection));

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionFreeXConnection","XCONN_DBG - at[%u] ActionFreeXConnection xconn %d ", OSTimeGet(), xconnection));

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionFreeXConnection", "xconn %d ", xconnection));
    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
#ifdef ENABLE_DAI_SDK_SESSION
        if((f_dai_session_callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
        {
            data.xconn = pcc->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_FREE, data);
        }
#endif

        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionFreeXConnection", "passed XCGetCoreConnection xconn %d ", xconnection));


        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To handle device close before DemuxUnroute */
#ifdef IRIS_LIVE
        XCON_IRIS_HandleFree(pcc);
#endif
        /* END_IRIS_LIVE */

#ifdef VG_SESSION_SUPPORT
        VGSS_CloseVGSession(pcc);
#endif /* VG_SESSION_SUPPORT */

        /* Send event to DBM to check if some pending xconn can be established */
        XCSendEventsOnDestruction(xconnection);
        /* CQ32370 DNF If we're in the XC_WAITING_CA state when the user requests to stop recording,
           the PSC does not stop the xconnection before freeing it so we have to do it for him! */
        if (pcc->state > XC_ESTABLISHED)
        {
         XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionFreeXConnection", "xconn %d has not been stopped before freeing (PSC misbehaviour?)! Stopping...", pcc->xconnection));
            XCStopXconnection(pcc, XC_ESTABLISHED);
        }

        xconn_type  = pcc->conn_type;
         /* Disable service before destroy xconnection. This will free up PMT handle. */
        DisableService(pcc);

        if((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
           (pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"ActionFreeXConnection",
                            "@@PMON@@,trace,mediacon,mc-freed,%u,fsnfmt=,hMC=0x%x",
                            pcc->xconnection, pcc->xconnection));
        }
        /* Destroy xconnection */
        XCDestroyXConnection(pcc);

        XCHandleXconnDestroyed(pcc);

        status = OK;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionFreeXConnection", "X48_CONN_Notify_Disconnected - %u and status=%d ", xconnection, status));

    /* Whatever happens we notify the PSC of disconnecting the X connection */
    if (status == (STATUS)OK)
    {
        XCNotifyDisconnectedToClient(pcc, XCONN_DISCONNECT_RESULT_OKAY);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionFreeXConnection", "exit status=%d ", status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCNotifyDisconnectedToClient
 *  Description   : Core function which notifies disconnects to all clients
 *
 *  Parameters    : CORE_CONNECTION *pcc, XCONN_DISCONNECT_RESULT result
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void XCNotifyDisconnectedToClient(CORE_CONNECTION *pcc, XCONN_DISCONNECT_RESULT result)
{
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    /* Whatever happens we notify the PSC of disconnecting the X connection */
    if (pcc->notify_client)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCNotifyDisconnectedToClient",
                          "X48_CONN_Notify_Disconnected for xconn:%d ", pcc->xconnection));
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 9",
                                "Notifying xconn_notify_disconnected for Xconnection %u",
                                pcc->xconnection));

        MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 8",
                                "Notifying xconn_notify_disconnected for Xconnection %u",
                                pcc->xconnection));

#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected)(
                                                                                pcc->xconnection,
                                                                                result);

            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_disconnected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_disconnected)(
                                                                                pcc->xconnection,
                                                                                result);
        }
#endif
    }
}


/*******************************************************************************
 *
 *  Function Name : XCDestroyXConnection
 *  Description   : Free resources and if the xconnection was completely
 *        configured, clear Timers, triggers.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to core connection structure.
 *  Changes       : xconn, prod, demux, cons arrays.
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
static STATUS XCDestroyXConnection(CORE_CONNECTION *pcc)
{
    PRODUCER_DEV_TYPE device_type;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    XFRONTEND_TYPE alternate_frontend_type = XINVALID_FRONTEND;
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if((f_dai_session_callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROY, data);
    }
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"XCDestroyXConnection","XCONN_DBG - at[%u] XCDestroyXConnection xconn %d ", OSTimeGet(), pcc->xconnection));

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    if(pcc->is_xcon_reconfig == XC_RECONFIG_CURRENTLY_NOT_ALLOWED)
    {
        /*If primary is not switched and the same is getting destroyed then if we try to switch shared xconn  prod type will be unkown. Hence secondary front end type is given as the reconfig prod type*/
        if(OK == XMW_LOCATOR_GetPrefLevelFrontEndType(pcc->xconnection, (XFRONTEND_TYPE_PREF_LEVEL)XFRONTEND_TYPE_PREF_LEVEL_SECONDARY, &alternate_frontend_type))
        {
            if(OK == ConvertApiFrontEndTypeToCoreType(&pcc->xc_reconfig_prod_dev_type, alternate_frontend_type))
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDestroyXConnection",
                    "CheckAndTriggerReconfigure to prod type[%d]",pcc->xc_reconfig_prod_dev_type));
                CheckAndTriggerReconfigure(pcc, XC_RECONFIG_CURRENTLY_NOT_ALLOWED);
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDestroyXConnection",
                    "ConvertApiFrontEndTypeToCoreType is failed for xconn[%d] of fe[%d]",pcc->xconnection, alternate_frontend_type));
            }

        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDestroyXConnection",
                "XMW_LOCATOR_GetPrefLevelFrontEndType is failed for xconn[%d]",pcc->xconnection));
        }
    }
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

    /* Update pending counters if xconnection if necessary */
    if (pcc->state == XC_PENDING)
    {
        if (pcc->pprod == NULL)
        {
           XCGetDeviceTypeFromXLocator(&pcc->src_cfg, &device_type);
           XCSubPendingProducer(&pcc->src_cfg, device_type);

        }
        if (pcc->pcons == NULL)
        {
            XCSubPendingConsumer(&pcc->dest_cfg);
        }
    }

#ifdef CI_BCM7325_SUPPORT
    /* Only for NewCo */
    CA_SetUnfreezeMode((void*)pcc->xconnection);
#endif

    /* Free resources */
    XCFreeXConnResources(pcc);

    /* Things to do only if the xconnection was not pending */
    if (pcc->state > XC_PENDING)
    {
        /* if there was a timer assosiated with xconnection - clear it here */
        XCClearXConnectionTimer(pcc->xconnection);

        /* release the XTV trigger in case it was not released by this moment */
        TrgXconnDestroyed(pcc->xconnection);

        /* Post PMT sem back */
        if ((pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
        || (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK)
#ifdef ENABLE_USBCAM_SUPPORT
        || (pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
#endif
        || (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK))
        {
            PostPMTSemaphore();
        }
    }

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    /* If there are any XCONs waiting on this XCON to be configured, then resume
     * Config of the waiting XCON as PENDING xcon is destroyed. */
    ResumeXconsWaitingOnGivenXcon(pcc->xconnection, TRUE /* XCON destroyed */);
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

    /* Set CORE_CONNECTION structure as available */
    XCGetLock();
    pcc->state = XC_AVAILABLE;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    pcc->is_xcon_reconfig = XC_RECONFIG_AVAILABLE;
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

    XCFreeLock();

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    /* After releasing the CORE_CONNECTION entry for NULL_CONSUMER XCON, notify
       disconnected to listeners. This notification is used by SVM_XCON_RESMON
       module when FEATURE_DAI_SCD is enabled. For other xcon types, disconnected
       notification will be sent by ActionFreeXConnection after further cleanup. */
    if (XCONNTYPE_NULL_CONSUMER == pcc->conn_type)
    {
        XCNotifyDisconnectedToClient(pcc, XCONN_DISCONNECT_RESULT_OKAY);
    }
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

    return(OK);
}
/*******************************************************************************
 *
 *  Function Name : XCIsXconnSharedAndSICApresent
 *  Description   : Checks whether the passed Xconn is a shared xconn
 *                  and SI or CA multicast address has already been added.
 *
 *  Parameters    : xconn - Xconnection no. to be checked
 *
 *  Changes       : None
 *  Returns       : TRUE : If it is a shared xconn and SI or CA multicast
 *                         Is already present.
 *
 *  ULive00779812
 ******************************************************************************/

static BOOLEAN XCIsXconnSharedAndSICApresent(XCONNECTION xconn)
{
    BOOLEAN status = FALSE;
    CORE_CONNECTION *pcc = NULL;
    UBYTE indx = 0;
    UBYTE num_share = 0;
    XC_PRODUCER *pprod = NULL;
    XC_IPFE_PRODUCER *ip_fe_prod = NULL;
    IP_STREAM_INFORMATION *temp_ip_stream_info = NULL;

    if(XCGetCoreConnection(xconn, &pcc) == OK)
    {
        pprod = pcc->pprod;

        if(pprod)
        {
            for(indx = 0; indx<MAX_XCONN_SHARING_PRODUCER; indx++)
            {
                /* if there is a pcc associated with this prod, then its shared with that xconn */
                if((pprod->pcc[indx] != NULL))
                {
                    /* increment the num of xconn sharing this prod */
                    num_share++;
                }
            }
        }

        /* if num_share is >= 2, it means prod is shared b/w two xconns */
        if(num_share >= 2)
        {
            /*The xconn shares the Producer */
            status = TRUE;
        }

        if(TRUE == status)
        {
            status = FALSE;

            ip_fe_prod = (XC_IPFE_PRODUCER *)pcc->pprod;

            if(ip_fe_prod)
            {
                for(indx = 0; indx < MAX_IP_STREAM_INFO;indx++)
                {
                    temp_ip_stream_info = &(ip_fe_prod->ip_stream_info[indx]);

                    if(( temp_ip_stream_info->stream_type == IP_STREAM_TYPE_SI_DATA)
                        || (temp_ip_stream_info->stream_type == IP_STREAM_TYPE_CA_DATA) )
                    {
                        status = TRUE;
                        break;
                    }
                }
            }
        }
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : XCupdateIPGlobalXconnection
 *  Description   : This function will check the global SI xconenction.
 *                  if it is changed then it will remove the SI and CA group
 *                  from current xconn and add it  to new xconn.
 *                  Also it will make the new xconn as global SI xconnection.
 *
 *  Parameters    :
 *        XCONNECTION xconn: Current global xconnection number.
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
static void XCupdateIPGlobalXconnection(XCONNECTION xconn)
{
#ifdef CDI

    CORE_CONNECTION *pcc = NULL;

    static XCONNECTION currentGlobalXconnection = XCONNECTION_INVALID;


    /* first time we are updating the static variable. */
    if(currentGlobalXconnection == XCONNECTION_INVALID)
    {
        currentGlobalXconnection = xconn;
    }

    if( ( xconn != XCONNECTION_INVALID ) && ( currentGlobalXconnection != xconn ) )
    {
        if (XCGetCoreConnection(xconn, &pcc) == OK)
        {
            /* ULive00779812 : We need remove and add the SI and CA multicast entries only if the
                Front-End has changed from the previous global xconn and the new global xconn
                else we need not do anything just update the currentGlobalXconnection */

            if(FALSE == XCIsXconnSharedAndSICApresent(xconn))
            {
                RemoveSpecificIPStreamFromXconnection(currentGlobalXconnection,IP_STREAM_TYPE_SI_DATA,FALSE);
                RemoveSpecificIPStreamFromXconnection(currentGlobalXconnection,IP_STREAM_TYPE_CA_DATA,FALSE);
                AddSICAStreamInfoToXconnection(xconn);
            }

            currentGlobalXconnection = xconn;
        }

    }
    else if ((XCONNECTION_INVALID == xconn) && (XCONNECTION_INVALID != currentGlobalXconnection))
    {
        /* Non-IP xconn is selected as global xconn
         * 1. currentGlobalXconnection needs to be set with invalid
         * 2. IPStreams needs to be removed from previous valid currentGlobalXconnection xconn
         */
        COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCupdateIPGlobalXconnection", "with XCONNECTION_INVALID - currentGlobalXconnection = %d",
            currentGlobalXconnection));
        if (XCGetCoreConnection(currentGlobalXconnection, &pcc) == OK)
        {
                RemoveSpecificIPStreamFromXconnection(currentGlobalXconnection,IP_STREAM_TYPE_SI_DATA,FALSE);
                RemoveSpecificIPStreamFromXconnection(currentGlobalXconnection,IP_STREAM_TYPE_CA_DATA,FALSE);
        }
        currentGlobalXconnection = xconn;
    }
#endif
}

/*******************************************************************************
 *
 *  Function Name : XCSendDestroyEvToDBM
 *  Description   : If the producer was a front-end, post a message to DBM saying
 *                  the xconnection has been destroyed to deschedule tables and
 *                  free the section filters and the subtables and the sections.
 *
 *  Parameters    : xconnection
 *  Returns       :
 *        OK: if events were sent properly.
 *        NOT_OK: if some error sending the events (problem with RTOS).
 *
 ******************************************************************************/
static STATUS XCSendDestroyEvToDBM(XCONNECTION xconnection)
{
    DBM_PL_XCONNECTION_INFORMATION xconn_info = {XCONNECTION_INVALID};
    DBM_PL_SYNC_RETURN dbm_returned_payload = {NOT_OK}; /* CQ 872249 Corrected the Return payload based on return event */
    OS_STATUS os_status = OS_FAILURE;
    STATUS ret_status = OK;
    ULONG ret_ev = 0;
    UBYTE attempts = MAX_ATTEMPTS_TO_POST_DESTROY_EV_TO_DBM;

    /* notify DBMan that xconnection  has been destroyed */
    xconn_info.xconnection = xconnection;
    xconn_info.common_tables_xconnection = XCGetXConnectionGlobalSiTables(xconnection);
    /*
     * This has to be a synchronous event because the DBM should disable
     * all the filters in the drivers before the SVM unroutes the demux.
     */

    /*
     * ULive00861223-CLONE of 780050: Failed Recording.
     * During random recording (2SR-ON),identified DBMAN Queue becomes full some
     * times. So DBM_EV_XCONNECTION_DESTROYED posting failed.Though DBM posting
     * failed, Destroy notification was sent to APP_TASK & SVM_TASK.
     * So, added retry mechanism with small delay.
     */
    while((os_status != OK) && (attempts))
    {
        os_status = OSQEasyPostSyncTimeout(&xconn_info,
                               sizeof(xconn_info),
                               DBM_EV_QUEUE,
                               SVM_TASK,
                               DBM_TASK,
                               DBM_EV_XCONNECTION_DESTROYED,
                               &ret_ev,
                               &dbm_returned_payload,
                               sizeof(dbm_returned_payload),
                               OS_NO_TIMEOUT);
        if (os_status != OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCSendDestroyEvToDBM","PAT_FATAL X:%d attempts:%d os_status:%d", xconnection, attempts, os_status));
            OSTimeDly(5);
        }
        attempts--;
    }

    if (os_status != OK)
    {
        ret_status = NOT_OK;
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCSendDestroyEvToDBM","PAT_FATAL Could not post X:%d DBM_EV_XCONNECTION_DESTROYED", xconnection));
    }
    else
    {
        ret_status = OK;
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCSendDestroyEvToDBM","X:%d DBM_EV_XCONNECTION_DESTROYED SUCCESS attempts:%d", xconnection, attempts));
    }

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
    XCXconnStatusDebug();
#endif

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : XCSendEventsOnDestruction
 *  Description   : If the producer was a front-end, post a message to DBM saying
 *        the xconnection has been destroyed.
 *        Although we are already in SVM_TSK, we check if with the available resources
 *        we can establish some pending xconnection via an event. This is to simplify
 *        the implementation, understanding and debugging of the software.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to the destroyed xconnection.
 *  Changes       : None.
 *  Returns       :
 *        OK: if events were sent properly.
 *        NOT_OK: if some error sending the events (problem with RTOS).
 *
 ******************************************************************************/
static STATUS XCSendEventsOnDestruction(XCONNECTION xconnection)
{
    STATUS status = OK;
    CORE_CONNECTION *pcc = NULL;
#ifdef ENABLE_SATCR_SUPPORT
    SATCR_PL_XCONNECTION_DESTROYED satcr_xconn_info = {XCONNECTION_INVALID};
    SATCR_PL_SYNC_RETURN satcr_ret_pl; /* CQ 872249 Corrected the Return payload based on return event */
    ULONG ret_ev = 0;
#endif /* ENABLE_SATCR_SUPPORT */

    status = XCSendDestroyEvToDBM(xconnection);

#ifdef ENABLE_MHSI_SUPPORT
    /*
     * Media conenction is updated to MHSI only after posting event to DBMAN
     * that the current xconnection destroyed. This is intentional because when
     * MHC goes and cancels the section, DBMAN will no need to take any action.
     * As DBMAN anyway has to cancel all the sections, so, we are handling after
     * posting to DBMAN.
     */
    SVM_MHSI_UpdateCommonXConnection(XCGetXConnectionGlobalSiTables(xconnection));
#endif
#ifdef ENABLE_MHC_SDLM_CLIENT
    SVM_SDLM_UpdateCommonXConnection(XCGetXConnectionGlobalSiTables(xconnection));
#endif

#ifdef ENABLE_ENC_SUPPORT
        SVM_ENC_UpdateCommonXConnection(XCGetXConnectionGlobalSiTables(xconnection));
#endif
#ifdef ENABLE_FEATURE_IBSI_RMD
        SVM_RMD_UpdateCommonXConnection(XCGetXConnectionGlobalSiTables(xconnection));
#endif

#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
        SVM_IpcSwDld_ConnectionUpdate(xconnection,NULL_DESTROYED,UPDATE_REASON_NONE);
#endif

#ifdef ENABLE_SATCR_SUPPORT
    if ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())
        || (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
    {
        /* Once the xconn is destroyed, this event gets posted to SATCR task to
         * clear the timers associated with the xconn; This is done to avoid the
         * retry timers being posted to SATCR task and retrying after the timer
         * gets elapsed, although the  xconn is actually destroyed. */
        satcr_xconn_info.xconnection = xconnection;

        if (OSQEasyPostSyncTimeout(&satcr_xconn_info,
                                   sizeof(satcr_xconn_info),
                                   SATCR_EV_QUEUE,
                                   SVM_TASK,
                                   SATCR_TASK,
                                   SATCR_EV_XCONNECTION_DESTROYED,
                                   &ret_ev,
                                   &satcr_ret_pl,
                                   sizeof(satcr_ret_pl),
                                   OS_NO_TIMEOUT) != OK)
        {
            status = NOT_OK;
        }
    }
#endif /* ENABLE_SATCR_SUPPORT */

    /* Notify application */
    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        XCNotifyXconnStatusToApp(pcc, XCONNSTATUS_DESTROYED);
    }

    /* Post msg to SVM to check later if some pending xconnection can be established */
    if (OSQEasyPost(NULL, 0, SVM_EV_QUEUE, SVM_TASK, SVM_TASK,
        SVM_EV_CHECK_PENDING_XCONNECTIONS) != OK)
    {
        status = NOT_OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCFreeXConnResources
 *  Description   : Call the "end" functions of the resources that are allocated
 *        by the given xconnection. It can also be called  when the xconnection
 *        is pending.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to xconnection structure.
 *  Changes       : prod, demux and cons arrays.
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
STATUS XCFreeXConnResources(CORE_CONNECTION *pcc)
{
    CONSUMER_CLASS *cons_class;
    DEMUX_CLASS *demux_class;
    UBYTE producer_xconn_index = 0;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;
    XC_NWFILE_PRODUCER * pfp = NULL;
    UBYTE demux_xconn_index = 0;

    /* GET - IP CQ1134276 */
    /* We need to Remove the multicast entries before we call HDIDemuxUnrouteXt */
    if( (OK == XCGetNwProducerSubType(pcc, &nw_prod_sub_type)) &&
        (OK == XCGetSharedProducerIndex (pcc, &producer_xconn_index)))

    {
        pfp = (XC_NWFILE_PRODUCER *)pcc->pprod;
        pfp->Remove_Multicast_Entries(pfp,producer_xconn_index);
    }

    if (pcc->pdemux != NULL)
    {

       if (XCGetSharedDemuxIndex (pcc, &demux_xconn_index) == OK)
        {
            if(OK == RESGetDemuxClass(&demux_class))
            {
                demux_class->end(pcc->pdemux, demux_xconn_index);
            }
        }
    }

    /* Free the resources that were allocated or configured */
    if (pcc->pprod != NULL)
    {
        /* find out the index of the xconnection in case the producer is being shared */
        if (XCGetSharedProducerIndex (pcc, &producer_xconn_index) == OK)
        {
            (*(pcc->pprod->end))(pcc->pprod, producer_xconn_index);
        }
    }

    if (pcc->pcons != NULL)
    {
        if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
        {
            cons_class->end(pcc->pcons);
        }
    }

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    SVMHNSM_DestroyLicenseDataSlot(pcc->xconnection);
#endif

    /* ULive01459482 */
    memset(&(pcc->service_state.serv_status_additional_info.serv_status_info), 0xFF,
                sizeof(pcc->service_state.serv_status_additional_info.serv_status_info)) ;

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : XCFreeXConnProdDemux
 *  Description   : It frees the prod and demux resources for a given xconn.
 *         Mainly to reconfig the same
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: pointer to xconnection structure.
 *  Changes       : prod and  demux  arrays.
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
STATUS XCFreeXConnProdDemux(CORE_CONNECTION *pcc)
{

    DEMUX_CLASS *demux_class;
    UBYTE producer_xconn_index = 0;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;
    XC_NWFILE_PRODUCER * pfp = NULL;
    UBYTE demux_xconn_index = 0;

    /* GET - IP CQ1134276 */
    /* We need to Remove the multicast entries before we call HDIDemuxUnrouteXt */
    if( (OK == XCGetNwProducerSubType(pcc, &nw_prod_sub_type)) &&
        (OK == XCGetSharedProducerIndex (pcc, &producer_xconn_index)))

    {
        pfp = (XC_NWFILE_PRODUCER *)pcc->pprod;
        pfp->Remove_Multicast_Entries(pfp,producer_xconn_index);
    }

    if (pcc->pdemux != NULL)
    {

       if (XCGetSharedDemuxIndex (pcc, &demux_xconn_index) == OK)
        {
            if(OK == RESGetDemuxClass(&demux_class))
            {
                demux_class->end(pcc->pdemux, demux_xconn_index);
            }
        }
    }

    /* Free the resources that were allocated or configured */
    if (pcc->pprod != NULL)
    {
        /* find out the index of the xconnection in case the producer is being shared */
        if (XCGetSharedProducerIndex (pcc, &producer_xconn_index) == OK)
        {
            (*(pcc->pprod->end))(pcc->pprod, producer_xconn_index);
        }
    }

#ifdef VG_SESSION_SUPPORT
    VGSS_CloseVGSession(pcc);
#endif /* VG_SESSION_SUPPORT */

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    SVMHNSM_DestroyLicenseDataSlot(pcc->xconnection);
#endif

    /* ULive01459482 */
    memset(&(pcc->service_state.serv_status_additional_info.serv_status_info), 0xFF,
                sizeof(pcc->service_state.serv_status_additional_info.serv_status_info)) ;

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCGetShareddemuxIndex
 *  Description   : Gets the Shared index from the demux resource.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: xconn structure.
 *        UBYTE shared_index: Shared index from the demux resource
 *  Changes       : None.
 *  Returns       : OK - If Given Core connection is part of the demux
 *                  resource being shared
 *                  NOT_OK - Given Core connection structure in not found
 *                  in the shared Producer resource
 *
 ******************************************************************************/
static STATUS XCGetSharedDemuxIndex(CORE_CONNECTION *pcc, UBYTE *shared_index)
{
    UBYTE i = 0;
    STATUS status = NOT_OK;

    /* find out the index of the xconnection in case the demux is being shared */
    for (i=0; i<MAX_XCONN_SHARING_DEMUX; i++)
    {
        if (pcc->pdemux->pcc[i] == pcc)
        {
            *shared_index = i;
            status = OK;
            break;
        }
    }

    return (status);
}

#ifdef ENABLE_CONTENT_STREAMING
/*******************************************************************************
 *
 *  Function Name : SVM_GetContentStreamingErrorCode
 *  Description   :
 *
 *
 *  Parameters    : XCONNECTION - xconnection number
 *                  ULONG *     - dest buffer to store the error code
 *
 *  Changes       : error_code
 *  Returns       : OK - on success
 *                  NOT_OK - on failure
 *
 *
 ******************************************************************************/
STATUS SVM_GetContentStreamingErrorCode(XCONNECTION xconnection, ULONG *error_code)
{
    SHORT slot = 0;
    STATUS status = NOT_OK;

    XCGetLock();
    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if ((xc_core_connections[slot].state != XC_AVAILABLE)
            && (xc_core_connections[slot].xconnection == xconnection)
            && (xc_core_connections[slot].conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK))
        {
            XCGetTranscodingError(&xc_core_connections[slot], error_code);
            status = OK;
            break;
        }
    }
    XCFreeLock();
    return status;
}
#endif /* ENABLE_CONTENT_STREAMING */
#if defined (ENABLE_CONTENT_STREAMING) || defined (ENABLE_SYNC_AND_GO)
/*******************************************************************************
 *
 *  Function Name : ActionNWIPStatusUpdateHdlr
 *  Description   : This function notifies to stop the content streaming.
 *
 *  Parameters    : void * - message payload
 *
 *  Returns       : OK - on success
 *                  NOT_OK - on failure
 *
 ******************************************************************************/
STATUS ActionNWIPStatusUpdateHdlr(void *payload)
{/*ULive01926749*/
    SHORT slot = 0;
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    payload = payload; /*To avoid PC Lint warnings*/

    XCGetLock();
    for(slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        pcc = &(xc_core_connections[slot]);

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "ActionNWIPStatusUpdateHdlr","XConnState:%d, XConnType:%d", pcc->state, pcc->conn_type));

        /*Handle for Content Transfer & SyncNGo scenarios*/
        if((XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK == pcc->conn_type)||(XCONNTYPE_TRANSFER_TO_NETWORK == pcc->conn_type))
        {
            status = OK;
            switch(pcc->state)
            {
                case XC_CONFIGURED:
                {
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                        {
                            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_HTTP_NETWORK_DOWN);
                        }
                    }
#else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_HTTP_NETWORK_DOWN);
                    }
                    else
                    {
                        status = NOT_OK;
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "ActionNWIPStatusUpdateHdlr","xconn_notify_connected is NULL"));
                    }
#endif
                }break;

                case XC_ESTABLISHED:
                case XC_WAITING_CA:
                case XC_RUNNING:
                {
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                        {
                            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_ERROR_HTTP_NETWORK_DOWN);
                        }
                    }
#else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_ERROR_HTTP_NETWORK_DOWN);
                    }
                    else
                    {
                        status = NOT_OK;
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "ActionNWIPStatusUpdateHdlr","xconn_notify_running is NULL"));
                    }
#endif
                }break;

                default:
                {
                    status = NOT_OK;
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "ActionNWIPStatusUpdateHdlr","Default/UnSupported XConn State:%d",pcc->state));
                }
            }
        }
    }
    XCFreeLock();
    return status;
}
#endif /* (ENABLE_CONTENT_STREAMING) || (ENABLE_SYNC_AND_GO) */

/*******************************************************************************
 *
 *  Function Name : XCUpdateXconnStopSettings
 *  Description   : Updates the xconnection stop settings
 *
 *
 *  Parameters    : CORE_CONNECTION* : pointer to the core connection
 *                  SVM_PL_STOP_XCONN* : payload of the xconn stop
 *
 *  Changes       : Updates the stop settings with corresponding sub module.
 *  Returns       : None
 *
 ******************************************************************************/
static void XCUpdateXconnStopSettings(CORE_CONNECTION *pcc, SVM_PL_STOP_XCONN *stop_xconn)
{
    VIDEO_STOP_MODES    stop_mode;
    CONSUMER_DEV_TYPE   cons_dev_type;

    if(pcc->state > XC_PENDING)
    {
        XC_CONSUMER     *pcons = pcc->pcons;

        ConvertDeviceTypeToSpecficConsType(&(pcons->cons_device), &cons_dev_type);
        switch (cons_dev_type)
        {
#ifdef ENABLE_CONTENT_STREAMING
            case CDT_DECODER_TO_DRM_TO_NETWORK:
                XCSetTranscodingError(pcons, stop_xconn->error_code);
                SVM_NotifyPlayToHttpError(pcc->xconnection,stop_xconn->error_code);
                break;
#endif /* ENABLE_CONTENT_STREAMING */
#ifdef ENABLE_SYNC_AND_GO
            case CDT_DECODER_TO_DRM_TO_FILE:
                XCSetTranscodingError(pcons, stop_xconn->error_code);
                break;
#endif /* ENABLE_SYNC_AND_GO */
            case CDT_DECODER:
                /* change video_stop_mode as requested by PSC,
                we have to addapt XSTOP_MODE (048) to VIDEO_STOP_MODES (HDI) */
                switch(stop_xconn->stop_mode)
                {
                    case XSTOP_MODE_FREEZE:
                        stop_mode = FZ_FRAME;
                        break;
                    case XSTOP_MODE_BLACK:
                        stop_mode = FZ_BLACK;
                        break;
                    default:
                        stop_mode = FZ_DEFAULT;
                        break;
                }
                /*ULIVE01930003*/
#ifdef ENABLE_ABR_LIVE_STREAMING
                RestoreDefaultStopMode(GetCurrentDefaultFreezeFrameMode());
#endif
                SetVideoStopMode(stop_mode, pcc->xconnection);
                break;

#ifdef ENABLE_SYNC_AND_GO
            case CDT_UNSPECIFIED:
                if (pcc->conn_type == XCONNTYPE_TRANSFER_TO_NETWORK)
                {
                    SVM_NotifyPlayToHttpError(pcc->xconnection,stop_xconn->error_code);
                }
                break;
#endif /* ENABLE_SYNC_AND_GO */

            default:
                break;
        }
    }
}

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
static void PrintXconnType(XCONNTYPE conn_type)
{
    /* max length is 9 */
    printf(" %-2d ", conn_type);    /* 3 char used */

    switch(conn_type)
    {
        case XCONNTYPE_LIVE_VIEWING:
            printf("LIVE  ");
            break;

        case XCONNTYPE_LIVE_PAUSE_RECORD:
            printf("LPAUSE");
            break;

        case XCONNTYPE_SCHEDULED_RECORD:
            printf("RECORD");
            break;

        case XCONNTYPE_PLAYBACK:
            printf("PLAYBK");
            break;

        case XCONNTYPE_NULL_CONSUMER:
            printf("NULLCN");
            break;

        case XCONNTYPE_TUNING_MONITORING:
            printf("TUNMON");
            break;

        case XCONNTYPE_VOD_PLAYBACK:
            printf("VODPLB");
            break;

        case XCONNTYPE_SERVICE_GROUP_DISCOVERY:
            printf("SRVGRP");
            break;

        case XCONNTYPE_NETWORK_FILE_PLAYBACK:
            printf("NFPLBK");
            break;

        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
            printf("TP2NET");
            break;

        case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
            printf("TP2DIS");
            break;

        case XCONNTYPE_TRANSFER_TO_NETWORK:
            printf("TRANSF");
            break;

        case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
            printf("SF_VER");
            break;

        case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
            printf("LIV2VD");
            break;

        case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
            printf("LIV2HD");
            break;

        case XCONNTYPE_PLAY_DRM_TO_NETWORK:
            printf("PLBD2N");
            break;

        case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
            printf("PLV2VD");
            break;

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to print xconn type */
        case XCONNTYPE_LDAI_SCD:
            printf("SCD   ");
            break;
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef ENABLE_USBCAM_SUPPORT
        case XCONNTYPE_USBCAM_LIVE_VIEWING:
            printf("USBCAM");
            break;
#endif

        default:
            printf("INVALD");
            break;
    }
    printf(" |");
}

static void PrintProducerInfo(XC_PRODUCER *prod)
{
    /* Max length 8 */
    printf(" %-1d ", prod->selected_fe); /*2 Used */

    switch(prod->selected_fe)
    {
        case PDT_SATFRONTEND:
            printf("SAT");
            break;

        case PDT_MEMORYFRONTEND:
            printf("MEM");
            break;

        case PDT_IPFRONTEND:
            printf("IPF");
            break;

        case PDT_FILE:
            printf("FIL");
            break;

        default:
            printf("INV");
            break;
    }

    printf (" %-2d", prod->prod_device.dev_no);

    printf (" |");
}

static void PrintDemuxInfo(XC_DEMUX *pdemux)
{
    /* Max length 5 */
    printf(" %-2d ", pdemux->demux_device.dev_no); /*3 used */
    printf ("   |");
}

static void PrintConsumerInfo(XC_CONSUMER *pcons)
{
    /* Max length 10 */
    if (pcons->cons_device.dev_type != DEVICE_TYPE_INVALID)
    {
        printf (" %-2d ", pcons->cons_device.dev_type);
    }

    switch(pcons->cons_device.dev_type)
    {
        case DEVICE_TYPE_TUNER:
            printf ("TUNE");
            break;

        case DEVICE_TYPE_PLUGGABLE_TUNER:
            printf ("PTUN");
            break;
        case DEVICE_TYPE_DEMUX:
            printf ("DEMX");
            break;
        case DEVICE_TYPE_DECODER:
            printf ("DEC ");
            break;
        case DEVICE_TYPE_NW_PRODUCER:
            printf ("NWPD");
            break;
        case DEVICE_TYPE_FILE:
            printf ("FILE");
            break;
        case DEVICE_TYPE_NULL_CONSUMER:
            printf ("NCON");
            break;
        case DEVICE_TYPE_TRANSCODER:
            printf ("TRAN");
            break;
        case DEVICE_TYPE_NETWORK_CONSUMER:
            printf ("NWCO");
            break;
        case DEVICE_TYPE_DUMMY_CONSUMER:
            printf ("DUMY");
            break;
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to print consumer info */
        case DEVICE_TYPE_PESFILTER_CONSUMER:
            printf ("PESF");
            break;
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        default:
            printf ("INV ");
            break;
    }

    printf(" %-2d", pcons->cons_device.dev_no); /*3 used */
    printf (" |");
}

static void PrintServiceStatus(SERVICE_STATUS  service_status)
{
    /* Max length 13 */
    printf(" %-2d ", service_status); /*3 used */

    switch(service_status)
    {
        case SS_STARTUP:
            printf("STARTING  ");
            break;

        case SS_DELIVERY_NOT_FOUND_IN_NIT:
            printf("NOT IN NIT");
            break;

        case SS_AWAITING_SIGNAL_LOCK:
            printf("AWAIT SGNL");
            break;

        case SS_ATTEMPTING_ALTERNATE_FREQ:
            printf("ALT FREQ  ");
            break;

        case SS_MISMATCHED_TS_ID_IN_PAT:
            printf("TS MISMATH");
            break;

        case SS_SERVICE_UNAVAILABLE:
            printf("UNAVAILABL");
            break;

        case SS_NO_SIGNAL_LOCK:
            printf("NO SIGNAL ");
            break;

        case SS_NO_SERVICE_SELECTED:
            printf("NO SERVICE");
            break;

        case SS_SERVICE_RUNNING:
            printf("RUNNING   ");
            break;

        case SS_AWAITING_SERVICE_INFORMATION:
            printf("WAITING-SI");
            break;

        default:
            printf("UNKNOWN   ");
            break;
    }

    printf (" |");
}

static void PrintXconnState(XC_STATE_MACHINE xconn_state)
{
    /* max length is 7 */
    printf(" %-1d ", xconn_state); /* 2 used */

    switch(xconn_state)
    {
        case XC_AVAILABLE:
            printf("FREE ");
            break;

        case XC_ALLOCATED:
            printf("ALLOC");
            break;

        case XC_PENDING:
            printf("PENDG");
            break;

        case XC_CONFIGURED:
            printf("CONFI");
            break;

        case XC_ESTABLISHED:
            printf("ESTAB");
            break;

        case XC_WAITING_CA:
            printf("W-CA ");
            break;

        case XC_RUNNING:
            printf("RUN  ");
            break;

        default:
            printf("INVLD");
            break;
    }

    printf (" |");
}

void XCXconnStatusDebug(void)
{
    USHORT slot;

    printf("XC_XCONN | SLOT | XCONN | CONN_TYPE |  STATE  | SERVICE_STATE | PRODUCER | DEMUX |  CONSUMER  |\n");
    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if((0 != xc_core_connections[slot].xconnection) &&(XC_AVAILABLE != xc_core_connections[slot].state))
        {
            printf("XC_XCONN |  %-2d  | %-5d%c|",
                slot,
                (int)xc_core_connections[slot].xconnection,
                ((GetCommonXconnectionNumber() == xc_core_connections[slot].xconnection) ? '*' : ' '));

        PrintXconnType(xc_core_connections[slot].conn_type);

            PrintXconnState(xc_core_connections[slot].state);

            PrintServiceStatus(xc_core_connections[slot].service_state.status);

            if(NULL != xc_core_connections[slot].pprod)
            {
                PrintProducerInfo(xc_core_connections[slot].pprod);
            }
            else
            {
                printf (" (nil)    |");
            }

            if(NULL != xc_core_connections[slot].pdemux)
            {
                PrintDemuxInfo(xc_core_connections[slot].pdemux);
            }
            else
            {
                printf (" (nil) |");
            }

            if(NULL != xc_core_connections[slot].pcons)
            {
                PrintConsumerInfo(xc_core_connections[slot].pcons);
            }
            else
            {
                printf (" (nil)      |");
            }


            printf("\n");
        }
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : IsTuningMonitoringInProgress
 *  Description   : When tuning monitoring is running, switching to
 *                : alternate front is not required since tuning monitoring
 *                : is requested by EPG (user)
 *                :
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : BOOLEAN : TRUE : Tuning monitoring is happening
 *                :           FALSE: Tuning monitoring is not happening
 *
 ******************************************************************************/
BOOLEAN IsTuningMonitoringInProgress(void)
{
    BOOLEAN is_tuning_monitoring_progress = FALSE;
    int slot = 0;
    XC_FRONTEND_PRODUCER *pprod = NULL;

    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if(xc_core_connections[slot].state >= XC_CONFIGURED)
        {
            /* Valid xconn */
            if(xc_core_connections[slot].conn_type == XCONNTYPE_TUNING_MONITORING)

            {
                /* Tuning monitoring xconn is active */
                is_tuning_monitoring_progress = TRUE;
                break;
            }
            else
            {
                pprod = (XC_FRONTEND_PRODUCER *)(xc_core_connections[slot].pprod);
                if ((NULL != pprod) &&
                    (pprod->prod.selected_fe == PDT_SATFRONTEND) &&
                    (pprod->current_service.signal_quality_enabled == TRUE))
                {
                    /* Tuning monitoring is enabled in non-Tuning monitoring xconn */
                    is_tuning_monitoring_progress = TRUE;
                    break;
                }
            }
        }
    }

    return is_tuning_monitoring_progress;
}

/*******************************************************************************
 *
 *  Function Name : XCGetCoreConnection
 *  Description   : Return the COREconnection structure for a given Xconnection
 *                value.
 *
 *  Parameters    :
 *        XCONNECTION: xconnection whose structure is being requested.
 *        CORE_CONNECTION**: output pointer to the structure.
 *  Changes       : None
 *  Returns       :
 *        OK: when the output pointer has be set properly with the structure add.
 *        ILLEGAL_PARAMETER:    when the xconnection doesn't exits.
 *
 ******************************************************************************/
STATUS XCGetCoreConnection(XCONNECTION xconnection, CORE_CONNECTION **pccon)
{
    USHORT slot;
    STATUS status = ILLEGAL_PARAMETER;

    if (xconnection != XCONNECTION_INVALID)
    {
        for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
        {
            if ((xc_core_connections[slot].xconnection == xconnection) &&
                (xc_core_connections[slot].state != XC_AVAILABLE))
            {
                *pccon = xc_core_connections + slot;
                 status = OK;
                 break;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCListGetIterator
 *  Description   : Return an iterator to current xconnection list.
 *
 *  Parameters    :
 *        SVM_XCON_LIST_ITERATOR* : output pointer to iterator.
 *
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void XCListGetIterator(SVM_XCON_LIST_ITERATOR *p_iter)
{
    p_iter->xcon_slot_index = 0u;
}

/*******************************************************************************
 *
 *  Function Name : XCListIteratorGetNext
 *  Description   : Return next xconnection being referenced by the iterator.
 *
 *  Parameters    :
 *        SVM_XCON_LIST_ITERATOR* : pointer to iterator.
 *
 *  Changes       : Iterator moved to next element
 *  Returns       :
 *        NULL if iterator has reached end of current xconnection list.
 *        CORE_CONNECTION* pointer to xconnection if there is a next xconneciton.
 *
 ******************************************************************************/
CORE_CONNECTION* XCListIteratorGetNext(SVM_XCON_LIST_ITERATOR *p_iter)
{
    USHORT slot;
    CORE_CONNECTION *pcc = NULL;

    /* start from the current iterator slot position */
    for (slot = p_iter->xcon_slot_index; slot < MAX_XCONNECTIONS; slot++)
    {
        if (xc_core_connections[slot].state != XC_AVAILABLE)
        {
            pcc = xc_core_connections + slot;
            p_iter->xcon_slot_index = slot + 1;
            break;
        }
    }

    return pcc;
}

/*******************************************************************************
 *
 *  Function Name : XCGetCoreConnectionList
 *  Description   : Return the COREconnection structure List for a given Xconnection
 *                value.
 *
 *  Parameters    :
 *        XCONNECTION: xconnection whose structure is being requested.
 *        CORE_CONNECTION***: output pointer to the list of structure.
 *  Changes       : None
 *  Returns       :
 *        OK: when the output pointer has be set properly with the structure list.
 *        ERROR:    when the memory allocated is not sufficient.
 *
 ******************************************************************************/
STATUS XCGetCoreConnectionList(CORE_CONNECTION **pccon,USHORT *core_conn_list_size)
{
    SHORT slot = 0;
    STATUS status = OK;
    USHORT pconn_index=0;

    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if ((xc_core_connections[slot].state != XC_AVAILABLE) &&
             (xc_core_connections[slot].xconnection != XCONNECTION_INVALID) &&
             ((xc_core_connections[slot].conn_type == XCONNTYPE_NULL_CONSUMER) ||
              (xc_core_connections[slot].conn_type == XCONNTYPE_LIVE_VIEWING) ||
              (xc_core_connections[slot].conn_type == XCONNTYPE_LIVE_PAUSE_RECORD) ||
              (xc_core_connections[slot].conn_type == XCONNTYPE_SCHEDULED_RECORD)||
              (xc_core_connections[slot].conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)))
        {
            if (pconn_index < *core_conn_list_size)
            {
                pccon[pconn_index++] = xc_core_connections + slot;
            }
            else
            {
                status = ERROR;
                break;
            }
        }
    }
    *core_conn_list_size = pconn_index;
    return status;
}

/*******************************************************************************
 *
 *  Function Name : COREResolveXconnectionXt
 *  Description   : Returns various fields of the CoreConnection - for the given xconn
 *
 *  Parameters    :
 *        XCONNECTION: xconnection whose information is being requested.
 *        others: output pointer to fields to be extracted from xconn info structures.
 *  Changes       : None
 *  Returns       :
 *        PARAMETER_ERROR: given xconnection is not valid.
 *        OK: the requested information is in the output parameters.
 *
 ******************************************************************************/
HDI_STATUS COREResolveXconnectionXt (XCONNECTION xconnection,
    DEVICE_NO *demux_device, PRODUCER_DEV_TYPE *prod_type, DEVICE_NO *prod_device,
    CONSUMER_DEV_TYPE *cons_type, DEVICE_NO *cons_device)
{
    USHORT slot;
    HDI_STATUS status = PARAMETER_ERROR;
    CORE_CONNECTION *pcc;
    XC_DECODER_CONSUMER *dec_cons;

    /* NULL pointer check */
    if((xconnection == XCONNECTION_INVALID) ||(NULL == demux_device) ||
        (NULL == prod_type) ||(NULL == prod_device) ||(NULL == cons_type) ||
        (NULL == cons_device))

    {
        return status;
    }

    XCGetLock();  /* Called by other tasks - we need to lock */

    /* find which slot in the xc_openxconnections array we need
    If we fail to find the xconnection then return a parameter error */
    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        pcc = &xc_core_connections[slot];

        /* Check if demux, consumer and producer are allocated before accessing
                                    the respective pointers. Return NOT_ALLOCATED to drivers incase any of the
                                    resources are not allocated for the xconnection*/
        if(pcc->xconnection == xconnection)
        {
            if(pcc->state >= XC_ALLOCATED)
            {
                if(pcc->pdemux != NULL)
                {
                    /* set the device id return values  */
                    *demux_device = pcc->pdemux->demux_device.dev_no;
                }
                else
                {
                    *demux_device = DEMUX_NOT_ALLOCATED;
                }

                if(pcc->pprod != NULL)
                {
                    /* device id, when producer or consumer are a file, is really the file-tag */
                    *prod_type = pcc->pprod->selected_fe;

                    if (*prod_type == PDT_FILE)
                    {
                        if (PlbGetFileTag(xconnection, (TAG *)prod_device) != OK)
                        {
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREResolveXconnectionXt", "PlbGetFileTag - NOT OK!"));
                        }
                    }
                    else
                    {
                        *prod_device = pcc->pprod->prod_device.dev_no;
                    }
                }
                else
                {
                    *prod_device = PRODUCER_NOT_ALLOCATED;
                }

                if(pcc->pcons != NULL)
                {
                    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), cons_type);
                    if (*cons_type == CDT_FILE)
                    {
                        *cons_device = (DEVICE_NO)((XC_FILE_CONSUMER *)pcc->pcons)->tag;
                    }
                    else
                    {
                        dec_cons = XCGetDecoderConsumer(pcc);
                        if (dec_cons != NULL)
                        {
                            *cons_device = dec_cons->cons.cons_device.dev_no;
                        }
                        else
                        {
                            *cons_device = pcc->pcons->cons_device.dev_no;
                        }
                    }
                }
                else
                {
                    *cons_device = CONSUMER_NOT_ALLOCATED;
                }

                status = OK;
            }
            break;
        }
    }

    XCFreeLock();

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCIsValid
 *  Description   : Checks the validity of the given Xconnection.
 *
 *  Parameters    : xconnection to check
 *  Changes       : None.
 *  Returns       :
 *        OK: given xconnection is valid.
 *        ILLEGAL_PARAMETER: given xconnection doesn't exist.
 *
 ******************************************************************************/
STATUS XCIsValid(XCONNECTION xconnection, XC_STATE_MACHINE * xc_state)
{
    USHORT slot;
    STATUS status = ILLEGAL_PARAMETER;

    /* find which slot in the xc_openxconnections array we need
    If we fail to find the xconnection then return a parameter error */
    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if ((xc_core_connections[slot].xconnection == xconnection)&&
           (XC_AVAILABLE != xc_core_connections[slot].state))
        {
            *xc_state = xc_core_connections[slot].state;
            status = OK;
            break;
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCIsXconnRunning
 *  Description   : Checks if the xconnection is running or not.
 *
 *  Parameters    : xconnection to check
 *  Changes       : None.
 *  Returns       :
 *        TRUE: xconn is running
 *        FALSE: xconn is not running.
 *
 ******************************************************************************/
BOOLEAN XCIsXconnRunning(XCONNECTION xconnection)
{
    USHORT slot;
    BOOLEAN xconn_running = FALSE;

    /* find xconn slot to which the intended xconn is assosciated*/
    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if ((xc_core_connections[slot].xconnection == xconnection)&&
           (XC_RUNNING == xc_core_connections[slot].state))
        {
            xconn_running = TRUE;
            break;
        }
    }
    return(xconn_running);
}

/*******************************************************************************
 *
 *  Function Name : XCIsVideoRunning
 *  Description   : Finds if video is running for the xconn using the decoder
 *
 *  Parameters    : OUT: ptr to boolean saying if video is running
 *  Changes       : None
 *  Returns       :
 *        OK:    if a video module is involved in some xonnection.
 *        NOT_OK: if no video module involve in any xconnection.
 *
 ******************************************************************************/
STATUS XCIsVideoRunning (BOOLEAN *video_running)
{
    USHORT i;
    CORE_CONNECTION *pcc;
    MODULE *video_module;
    XC_DECODER_CONSUMER *dec_cons = NULL;
    STATUS status = NOT_OK;

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        pcc = xc_core_connections + i;
        if (xc_core_connections[i].state > XC_PENDING)
        {
            if (pcc->pcons->cons_device.dev_type == DEVICE_TYPE_DECODER)
            {
                dec_cons     = XCGetDecoderConsumer(pcc);
                video_module = dec_cons->modules[CT_VIDEO];

                if (ComponentState(video_module) == CS_RUNNING)
                {
                    *video_running = TRUE;
                }
                else
                {
                    *video_running = FALSE;
                }
                status = OK;
                break;
            }
        }
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCGetComponentStatus
 *  Description   : Finds the status of the specified component for the given
 *                  xconnection
 *
 *  Parameters    : IN: xconnection and component_type
 *                  OUT: ptr to component status
 *  Changes       : None
 *  Returns       :
 *        OK:    if the specified component is involved in given xonnection and its status
 *            has been written in the output parameter.
 *        NOT_OK: if the specified component is not involve in given xconnection.
 *
 ******************************************************************************/
STATUS XCGetComponentStatus (COMPONENT_TYPE component_type, XCONNECTION xconnection,
                             COMPONENT_STATUS *component_status)
{
    CORE_CONNECTION *pcc;
    MODULE *module;
    STATUS status = NOT_OK;
    XC_DECODER_CONSUMER *dec_cons = NULL;

    /* Initialise output parameter as not running */
    *component_status = CS_NOT_RUNNING;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        /* Allow this only if xconnection has a decoder associated and is totally configured */
        if (((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
            (pcc->conn_type == XCONNTYPE_VOD_PLAYBACK) ||
#ifdef ENABLE_NWFILE_PLAYBACK
            (pcc->conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
#endif
#ifdef ENABLE_USBCAM_SUPPORT
            (pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) ||
#endif
            (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE) ||
            (pcc->conn_type == XCONNTYPE_PLAYBACK)) &&
            (pcc->state > XC_PENDING))
        {
            dec_cons    = XCGetDecoderConsumer(pcc);
            module = dec_cons->modules[component_type];
            *component_status = ComponentState(module);
            status = OK;
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCIsProducerConfigured
 *  Description   : Checks to see if sharing xconn exists and if it does finds
 *                  out if the shared xconn is in configured state.
 *
 *  Parameters    : XC_PRODUCER *pprod -pointer to shared producer
 *
 *  Returns       : TRUE if any of the shared xconn is in configured state.
 *                  else FALSE
 *
 ******************************************************************************/

BOOLEAN XCIsProducerConfigured(XC_PRODUCER *pprod)
{
    USHORT i = 0;
    BOOLEAN is_configured = FALSE;

    for(i = 0; i < MAX_XCONN_SHARING_PRODUCER; i++)
    {
        if( (NULL != pprod->pcc[i]) && (PROD_CONFIGURED == pprod->prod_configure_state[i]))
        {
            is_configured = TRUE;
            break;
        }
    }
    return is_configured;
}
/*******************************************************************************
 *
 *  Function Name : XCInitXConnSemaphore
 *  Description   : Function to initialise the xconnection semaphore
 *  Parameters    : None.
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
void XCInitXConnSemaphore(void)
{
#ifdef USE_OSAL_INTERFACE_API
    OSAL_CreateMutex(&xconn_mutex,NULL);
#else
    xc_sync.semaphore = OSSemCreate(1);
#endif
}

#ifdef USE_OSAL_INTERFACE_API
/*******************************************************************************
 *
 *  Function Name : XCGetLock
 *  Description   : Controls the semaphore that protects access to the Xconnection
 *        management structures. These functions should be used when
 *        any task wishes to obtain a CORE_CONNECTION structure and then
 *        released once manipulation or interrogation of the CORE_CONNECTION
 *        has completed.
 *
 *  Parameters    : none
 *  Changes       : xc_sync.
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
#ifdef CORE_XCONN_LEVEL3_DBG111
STATUS XCGetLock_Dbg(void)
#else
STATUS XCGetLock(void)
#endif
{
    OSAL_STATUS status;

    status = OSAL_LOCK_MUTEX(xconn_mutex);
    return ((status == OSAL_STATUS_OK) ? OK : NOT_OK);
}
/*******************************************************************************
 *
 *  Function Name : XCFreeLock
 *  Description   : releases the semaphore which protects access to the Xconnection
 *
 *  Parameters    : none
 *  Changes       : xc_sync
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
#ifdef CORE_XCONN_LEVEL3_DBG111
STATUS XCFreeLock_Dbg(void)
#else
STATUS XCFreeLock(void)
#endif
{
    OSAL_STATUS status;

    status = OSAL_UNLOCK_MUTEX(xconn_mutex);
    return ((status == OSAL_STATUS_OK) ? OK : NOT_OK);
}

#else
/*******************************************************************************
 *
 *  Function Name : XCGetLock
 *  Description   : Controls the semaphore that protects access to the Xconnection
 *        management structures. These functions should be used when
 *        any task wishes to obtain a CORE_CONNECTION structure and then
 *        released once manipulation or interrogation of the CORE_CONNECTION
 *        has completed.
 *
 *  Parameters    : none
 *  Changes       : xc_sync.
 *  Returns       :
 *        OK: alwa.ys
 *
 ******************************************************************************/
STATUS XCGetLock(void)
{
    UBYTE task_id;
    UBYTE err;

    task_id = OSGetTaskID();

    if(xc_sync.locked)
    {
        if(task_id == xc_sync.task_id)
        {
            xc_sync.locked++;
            return(OK);    /* semaphore already locked by this task */
        }
    }

    /* semaphore locked by other task, we have to wait */
    OSSemPend(xc_sync.semaphore, 0, &err);
    xc_sync.locked++;
    xc_sync.task_id = task_id;

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : XCFreeLock
 *  Description   : releases the semaphore which protects access to the Xconnection
 *
 *  Parameters    : none
 *  Changes       : xc_sync
 *  Returns       :
 *        OK: always.
 *
 ******************************************************************************/
STATUS XCFreeLock()
{
    UBYTE task_id;

    task_id = OSGetTaskID();

    if(xc_sync.locked)
    {
        if(xc_sync.task_id == task_id)
        {
            xc_sync.locked--;
            if(xc_sync.locked == 0)
            {
                xc_sync.task_id = 0; /* used as an invalid task_id */
                OSSemPost (xc_sync.semaphore);
            }
        }
    }

    return(OK);
}
#endif

/*********************************************************************
 * Function: ActionRunXConnection
 *
 * Description: Called from the SVM task to run xconn resources.
 *
 *
 * Parameters:  IN   *payload
 * Changes:  consumer and producer objects
 * Returns:
 *        OK: if resources running.
 *        ILLEGAL_PARAMETER: if xconnection not valid.
 *        NOT_OK: error running some resource.
 *
 *********************************************************************/
STATUS ActionRunXConnection(void *payload)
{
    PRODUCER_CLASS *prod_class;
    CONSUMER_CLASS *cons_class;
    XCONNECTION xconnection;
    CORE_CONNECTION *pcc;
    STATUS status;
    UBYTE producer_xconn_index = 0;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

    /* Extract xconnection from payload */
    xconnection = ((SVM_PL_RUN_XCONN*)payload)->xconnection;

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 15", "ActionRunXConnection called for Xconnection %u", xconnection));
    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 14", "ActionRunXConnection called for Xconnection %u", xconnection));
    XCONN_LEVEL2_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"ActionRunXConnection","CCA conn %d", xconnection));

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionRunXConnection","XCONN_DBG - at[%u] ActionRunXConnection xconn %d", OSTimeGet(), xconnection));


    /* Get CORE_CONNECTION structure */
    status = XCGetCoreConnection(xconnection, &pcc);

    if (status == OK)
    {
#ifdef ENABLE_DAI_SDK_SESSION
        if((f_dai_session_callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
        {
            data.xconn = pcc->xconnection;
            data.xconn_type = XCONNTYPE_LIVE_VIEWING;
            f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN, data);
        }
#endif

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To handle starting of injection */
#ifdef IRIS_LIVE
        XCON_IRIS_HandleRun(pcc);
#endif
        /* END_IRIS_LIVE */

        if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
        {
            cons_class->xconn_run(pcc->pcons);
        }

        /* find out the index of the xconnection in case the producer is being shared */
        if (XCGetSharedProducerIndex (pcc, &producer_xconn_index) == OK)
        {
            status = RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class);
            if(OK == status)
            {
                status |= prod_class->xconn_run(pcc->pprod, producer_xconn_index);
            }
        }
        else
        {
            status = XSTATUS_ERROR;
        }

        if (status == OK)
        {
            /* Wait for CA for recording, streaming to vertical device, streaming from vertical device connections */
            if ((pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD)
            || (pcc->conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)
            || (pcc->conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE)
            || (pcc->conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE)
            || (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
#ifdef ENABLE_USBCAM_SUPPORT
            || (pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
#endif
            )
            {
                XCGetLock();
                pcc->state = XC_WAITING_CA;
                XCFreeLock();
            }
            else if ((XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK == pcc->conn_type)
                || (XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE == pcc->conn_type))
            {
                /* Wait for CA response for Transcoding. */
                XCGetLock();
                pcc->state = XC_WAITING_CA;
                XCFreeLock();
            }
            else
            {
                XCGetLock();
                pcc->state = XC_RUNNING;
                XCFreeLock();

                /* Notify the PSC that the xconnection is running */
                if (pcc->notify_client)
                {
#ifdef ENABLE_MHC_SUPPORT
                    for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                    {
                        if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                        {
                            (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_OKAY);

                        }
                    }
#else
                    if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                    }
#endif
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionRunXConnection", "Notify running %d", pcc->xconnection));
                }
            }
        }
        else
        {
            if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
            {
                cons_class->xconn_stop(pcc->pcons); /* stop consumer */
            }

            if(OK == RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class))
            {
                prod_class->xconn_stop(pcc->pprod); /* stop producer */
            }
        }

        if((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
           (pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"ActionRunXConnection",
                            "@@PMON@@,trace,mediacon,mc-running,%u,fsnfmt=,hMC=0x%x",
                            pcc->xconnection, pcc->xconnection));
        }
    }

    /* Notifications of errors are done in consumer and producer handling software. */
    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionRunXConnection","CCA conn %d status 0x%X", xconnection, status));

    return(status);
}



/*********************************************************************
 * Function: ActionStopXConnection
 *
 * Description: Called from the SVM task to stop xconnection resouces.
 *
 * Parameters:  IN   *payload
 * Changes: producer and consumer objects.
 * Returns:
 *        NOT_OK: xconn invalid or some problem stopping a resouce
 *        OK: resouces stopped properly.
 *
 *********************************************************************/
STATUS ActionStopXConnection(void *payload)
{
    XCONNECTION xconnection = ((SVM_PL_STOP_XCONN*)payload)->xconnection;
    CORE_CONNECTION *pcc;
    STATUS status;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopXConnection","CCA conn %d", xconnection));

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopXConnection","XCONN_DBG - at[%u] ActionStopXConnection xconn %d", OSTimeGet(), xconnection));

    /* Get CORE_CONNECTION structure */
    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        XCUpdateXconnStopSettings(pcc, ((SVM_PL_STOP_XCONN*)payload));

        status = XCStopXconnection(pcc, XC_ESTABLISHED);

        /* Errors are notified from resources */
        /* Other bits of notify_psc are now used - do not test if == TRUE */
        if ((status == OK) && (pcc->notify_client != (UBYTE)FALSE))
        {
#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
            {
               if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
               {
                   (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(xconnection, XCONN_STOP_RESULT_OKAY);

               }
            }
#else
            if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
            {
                (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(xconnection, XCONN_STOP_RESULT_OKAY);
            }
#endif
            IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 2", "ActionStopXConnection xconn_notify_stopped for Xconnection %u", xconnection));

            MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 5", "ActionStopXConnection xconn_notify_stopped for Xconnection %u", xconnection));

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopXConnection", "Notify stopped %d", xconnection));
        }

        if((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
           (pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"ActionStopXConnection",
                            "@@PMON@@,trace,mediacon,mc-stopped,%u,fsnfmt=,hMC=0x%x",
                            pcc->xconnection, pcc->xconnection));
        }
    }

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopXConnection","CCA conn %d status OK", xconnection));

    return OK;
}


/*********************************************************************
 * Function:     XCStopXconnection
 *
 * Description: Stop resources of given xconnection and update the state
 *                machine also with the given value. We need the new
 *                state because the new state is different if we stop
 *                the xconnection because of an error.
 *
 * Parameters:
 *        CORE_CONNECTION: xconnection to be stopped
 * Changes: None
 * Returns:
 *        OK : xconn properly stopped
 *        NOT_OK: some problem stopping some of the resources
 *
 *********************************************************************/
STATUS XCStopXconnection(CORE_CONNECTION *pcc, XC_STATE_MACHINE xc_state)
{
    STATUS status = OK;
    PRODUCER_CLASS *prod_class;
    CONSUMER_CLASS *cons_class;
#ifdef ENABLE_ABR_LIVE_STREAMING
    SERVICE_REF service_ref = {0};
    IP_DELIVERY_DESC_EX delivery_params = {0};
    XC_DECODER_CONSUMER *dec_cons = NULL;
    MODULE *video_mod = NULL;
#endif

#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCStopXconnection","XCONN_DBG - at[%u] XCStopXconnection xconn %d", OSTimeGet(), pcc->xconnection));

#if defined(ENABLE_DRM_ABR) || defined(ENABLE_ABR_CLEAR)
    if((pcc->conn_id == E_XCONNID_ABR_VOD_PLAY) && (xc_state == XC_CONFIGURED))
    {
        AbrHandleLastPlayPosition(pcc->xconnection,pcc->conn_type);
    }
#endif
#ifdef ENABLE_DAI_SDK_SESSION
    if((f_dai_session_callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
       (pcc->state > XC_ESTABLISHED))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP, data);
    }
#endif

    /* BEGIN_IRIS_LIVE */
    /* PURPOSE: To handle stopping of injection */
#ifdef IRIS_LIVE
    XCON_IRIS_HandleStop(pcc);
#endif
    /* END_IRIS_LIVE */

    /* xconn_stop is not called while destroying a NULL consumer type. This change ensures to call xconn_stop before
    freeing the xconnection. The CA service is requested to be closed thro' CASM in xconn_stop */

    if ( ( pcc->conn_type == XCONNTYPE_NULL_CONSUMER ) && ( pcc->state >= XC_ESTABLISHED ))
    {

/* BEGIN_IRIS_DATA */
/* PURPOSE: For SCD riding on NULL connection need to notify stop notification to stop SCD*/
#ifdef IRIS_DATA
        XCON_IRIS_HandleNullStop(pcc);
#endif
/*END_IRIS_DATA*/

        /* Stop consumer */
        if(OK == RESGetConsumerClass(DEVICE_TYPE_NULL_CONSUMER, &cons_class))
        {
            status = cons_class->xconn_stop(pcc->pcons);
        }
    }
    else
    {
        /* Stop resources only it the xconn is streaming
        (running or waiting for CA permit) */
        if ( pcc->state > XC_ESTABLISHED )
        {
            if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
            {
                status = cons_class->xconn_stop(pcc->pcons);  /* Stop consumer */
            }

            if(OK == RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class))
            {
                status |= prod_class->xconn_stop(pcc->pprod); /* stop producer */
            }
        }
/*CQ1955970: When tuned to an OTT service, if the ethernet cable is unplugged (i.e signal unlocked),the hourglass OSD
 was displayed over a default frame- this was changed to freeze frame as a new requirement(ref CQ1930003). But on channel change
 to another OTT service (still signal not locked), the previous service's frame was still displayed since the video decoder is not stopped
 (HDIStopVideoXT())because the previous xconn was in configured state (not running) at the time of channel change.
 Therefore, if an OTT service in configured state, we reset the default mode to drivers here.*/
#ifdef ENABLE_ABR_LIVE_STREAMING
        else if (pcc->state == XC_CONFIGURED )
        {
            GetCurrentServiceRef(pcc, &service_ref);

            if(OK == GetNwfDeliveryParams(&service_ref,&delivery_params))
            {
                if(HTTP_ABR_PLAYBACK == delivery_params.del_type)
                {
                    dec_cons = XCGetDecoderConsumer(pcc);
                    video_mod = dec_cons->modules[CT_VIDEO];

                     if (NULL != video_mod)
                    {
                        video_mod->method->control->StopDecoding(video_mod);
                    }
                }
            }
        }
#endif
        /* Update new state only if the xconnection was established, otherwise
        the state remains the same */
        if (pcc->state > XC_CONFIGURED)
        {
            XCGetLock();
            pcc->state = xc_state;
            XCFreeLock();
        }
    }

    return(status);
}



/*********************************************************************
 * Function:     XCGetXconnType
 *
 * Description: returns STATIC xconn for the given xconnection
 *
 * Parameters:
 *        XCONNECTION: dynamic connection
 *        XCONNTYPE: xconnection type
 * Changes: None
 * Returns:
 *        OK : if conn_id has the information.
 *        NOT_OK: xconnection is not valid.
 *
 *********************************************************************/
STATUS XCGetXconnType(XCONNECTION xconnection, XCONNTYPE * xconn_type)
{
    STATUS status = NOT_OK;
    SHORT i;

    XCGetLock();  /* Called by other tasks - we need to lock */

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state > XC_AVAILABLE) &&
            (xc_core_connections[i].xconnection == xconnection))
        {
            *xconn_type = xc_core_connections[i].conn_type;
            status = OK;
        }
    }

    XCFreeLock();
    return(status);
}


/*********************************************************************
 * Function:     XCGetLiveXconnectionValue
 *
 * Description: Returns xconnection of Live-view if it exists,
 *                XCONNECTION_INVALID otherwise.
 *      CAUTION:    If some part of the software wants to use this function
 *                    to get the live-viewing xconnection; it has to be sure
 *                    that there is a Live-viewing running. This function is
 *                    used in DSMCC part but it will be executed only when
 *                    a PMT arrives and DSMCC components are selected; and this
 *                    happens only when a live-viewing is running.
 *
 * Parameters:  void
 * Changes:    None
 * Returns: xconnection
 *
 *********************************************************************/
XCONNECTION XCGetLiveXconnectionValue(void)
{
    UBYTE i;
    XCONNECTION xconnection = XCONNECTION_INVALID;

    XCGetLock();   /* Called by other tasks - we need to lock */

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state > XC_PENDING) &&
            ((XCONNTYPE_LIVE_VIEWING == xc_core_connections[i].conn_type) ||(XCONNTYPE_VOD_PLAYBACK == xc_core_connections[i].conn_type)))
        {
            xconnection = xc_core_connections[i].xconnection;
            break;
        }
    }

    XCFreeLock();

    return(xconnection);
}



/*********************************************************************
 * Function:     XCGetDecXconnection
 *
 * Description: Returns the xconnection that is currently being displayed on the screen
 *
 * Parameters:
 *            None
 * Changes:    None
 * Returns: xconnection or XCONNECTION_INVALID otherwise.
 *
 *********************************************************************/
XCONNECTION XCGetDefaultDecoderXconnection(void)
{
    UBYTE i;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    CONTEXT *context_data = NULL;

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state > XC_ESTABLISHED) &&
            ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_PLAYBACK) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_VOD_PLAYBACK)||
             (xc_core_connections[i].conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)||
#ifdef ENABLE_USBCAM_SUPPORT
             (xc_core_connections[i].conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) ||
#endif
             (xc_core_connections[i].conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)))
        {
            /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
            if(OK == CONTEXT_GetContextByXconnection(xc_core_connections[i].xconnection,&context_data))
            {
                if(context_data->b_primary)
                {
                    xconnection = xc_core_connections[i].xconnection;
                    break;
                }
            }
        }
    }

    return(xconnection);
}


#ifdef COMMON_XCONNECTION_ENHANCEMENT
/*********************************************************************
 * Function: XCCheckIfSameSource
 *
 * Description: This function returns TRUE if live and record are
 *             : sharing the same resource.
 * Parameters: live_pcc: live pcc xconnection
 *           : rec_pcc: record xconnection
 * Changes: same_source
 *          : TRUE - If rec_pcc is review buffer for live_pcc
 *          : FALSE - If rec_pcc is not the review buffer for live_pcc
 * Returns: OK, NOT_OK
 *
 *********************************************************************/
static STATUS XCCheckIfSameSource(CORE_CONNECTION *live_pcc, CORE_CONNECTION *rec_pcc, BOOLEAN *same_source)
{
    STATUS status = NOT_OK;

    if ((live_pcc != NULL) && (rec_pcc != NULL) && (same_source != NULL) &&
        (live_pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
        (rec_pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD))
    {
        *same_source = FALSE;

        /* Live and record xconnections are checked for shared tuners. Though this is not very accurate, it works in most of the cases.
         * If a simpler/better solution is available, this function can be replaced with that. */
        if (rec_pcc->existing_xconnection == live_pcc->xconnection)
        {
            *same_source = TRUE;
        }

        COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckIfSameSource", "LX:%d  LS:%d  RX:%d  RS:%d same_source: %d", live_pcc->xconnection, live_pcc->existing_xconnection,
            rec_pcc->xconnection, rec_pcc->existing_xconnection, *same_source));

        status = OK;
    }

    COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckIfSameSource", "status:%d", status));

    return (status);
}

/* XCONNECTION XCGetXConnectionGlobalSiTables(XCONNECTION xconnection_destroyed)
   This function is moved out of the project define with new name XCGetEnhancedXConnectionGlobalSiTables,
   which is called from new wrapper api XCGetXConnectionGlobalSiTables defined in this file */

#else

/* XCONNECTION XCGetXConnectionGlobalSiTables(XCONNECTION xconnection_destroyed)
   This function is moved out of the project define with new name XCGetLegacyXConnectionGlobalSiTables,
   which is called from new wrapper api XCGetXConnectionGlobalSiTables defined in this file */

#endif /* COMMON_XCONNECTION_ENHANCEMENT */

/*********************************************************************
 * Function:     XCGetXConnectionGlobalSiTables
 *
 * Description: Based on the COMMON_XCONNECTION_ENHANCEMENT, invokes
              : either XCGetEnhancedXConnectionGlobalSiTables or
              : XCGetLegacyXConnectionGlobalSiTables.
              : Returns the xconnection that has to be used to keep
 *            : the global SI tables updated in the DBM. It receives as parameter the
 *            : xconnection that is going to be destroyed so it returns a
 *            : different one.
 *
 * Parameters: XCONNECTION: xconnection that is going to be destroyed
 * Changes: None
 * Returns: xconnection or XCONNECTION_INVALID otherwise.
 *
 *********************************************************************/
XCONNECTION XCGetXConnectionGlobalSiTables(XCONNECTION xconnection_destroyed)
{
    STATUS status = ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;

#if defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
    USHORT installation_mode = INVALID_MODE;

    status = APIGetInstallationMode(&installation_mode);
    if(IPMC_OTT_MODE != installation_mode)
    {
        xconnection = XCGetLegacyXConnectionGlobalSiTables(xconnection_destroyed);
    }
    else
    {
        xconnection = XCGetEnhancedXConnectionGlobalSiTables(xconnection_destroyed);
    }
#elif defined(COMMON_XCONNECTION_ENHANCEMENT)
    xconnection = XCGetEnhancedXConnectionGlobalSiTables(xconnection_destroyed);
#else
    xconnection = XCGetLegacyXConnectionGlobalSiTables(xconnection_destroyed);
#endif

    return(xconnection);
}


/*********************************************************************
 * Function:     XCGetEnhancedXConnectionGlobalSiTables
 *
 * Description: Returns the xconnection that has to be used to keep
 *            : the global SI tables updated in the DBM. It receives as parameter the
 *            : xconnection that is going to be destroyed so it returns a
 *            : different one. The priority of selection for common is:
 *            : 1. NULL consumer
 *            : 2. Scheduled recording
 *            : 3. Live
 *
 * Parameters: XCONNECTION: xconnection that is going to be destroyed
 * Changes: None
 * Returns: xconnection or XCONNECTION_INVALID otherwise.
 *
 *********************************************************************/
#ifdef COMMON_XCONNECTION_ENHANCEMENT
static XCONNECTION XCGetEnhancedXConnectionGlobalSiTables(XCONNECTION xconnection_destroyed)
{
    UBYTE i;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    USHORT xconn_src_network_id = 0;
    BOOLEAN is_registered_ts = FALSE;
    USHORT xconn_src_ts_id;
    UBYTE j = 0;
    CORE_CONNECTION *rec_pcc[XC_MAX_NUM_RECORD_XCONN];
    CORE_CONNECTION *live_pcc = NULL;
    CORE_CONNECTION *null_cons_pcc = NULL;
    /* CR2097774 */
    CORE_CONNECTION *live_to_vertical_or_horizontal_pcc[XC_MAX_NUM_LIVE_TO_VERTICAL_OR_HORIZONTAL_XCONN];
    CORE_CONNECTION *pcc = NULL;
    UBYTE num_rec_xconnections = 0;
    UBYTE num_live_to_vertical_xconnections = 0;
    UBYTE rec_xconn_count;
    UBYTE live_to_vertical_xconn_count;
    XCONNECTION current_dbm_xconnection;
    BOOLEAN same_source;
    PRODUCER_DEV_TYPE home_network_device_type;
    DEVICE_NO home_device_number;
    BOOLEAN is_home_network = FALSE;

    if((GetHomeTSMonitoringStatus() == TRUE) && (XCGetHomeNetworkDeviceData(&home_network_device_type, &home_device_number) == OK))
    /* Skip the common table xconnection selection code if Home TS monitoring is not underway */
    {
        /* Initialize rec_pcc pointers */
        for (rec_xconn_count = 0; rec_xconn_count < XC_MAX_NUM_RECORD_XCONN; rec_xconn_count++)
        {
            rec_pcc[rec_xconn_count] = NULL;
        }

        /* CR2097774 */
        /* Initialize live_to_vertical_or_horizontal_pcc pointers */
        for (live_to_vertical_xconn_count = 0; live_to_vertical_xconn_count < XC_MAX_NUM_LIVE_TO_VERTICAL_OR_HORIZONTAL_XCONN; live_to_vertical_xconn_count++)
        {
            live_to_vertical_or_horizontal_pcc[live_to_vertical_xconn_count] = NULL;
        }

        for (i = 0; i < MAX_XCONNECTIONS; i++)
        {
           /* Only Xconnection which is (>=CONFIGURED) can be taken as GlobalSiTableXconn.
               Xconnection which is in Pending should not be considered here */
            if ((xc_core_connections[i].state > XC_PENDING) &&
                (xc_core_connections[i].xconnection != xconnection_destroyed))
            {
                xconn_src_network_id = (USHORT)
                    ((xc_core_connections[i].src_cfg.type.event.original_network_id[0] <<8 )
                        |(xc_core_connections[i].src_cfg.type.event.original_network_id[1]));


                /* Check if there is a registered home TS */
                if (num_of_ts_id_registered > 0)
                {
                    xconn_src_ts_id = (USHORT)((xc_core_connections[i].src_cfg.type.event.transport_stream_id[0] << 8 )
                                               |(xc_core_connections[i].src_cfg.type.event.transport_stream_id[1]));
                    for (j = 0; j < num_of_ts_id_registered; j++)
                    {
                        if (( xconn_src_network_id == registered_home_ts[j].original_network_id ) &&
                            ( xconn_src_ts_id == registered_home_ts[j].transport_stream_id ))
                        {
                            is_registered_ts = TRUE;
                            break;
                        }
                    }
                }
                else
                {
                    /* CQ01254096*/
                    is_home_network = IsHomeNetwork(xconn_src_network_id);

                    if((is_home_network == TRUE) &&
                       (xc_core_connections[i].pprod->selected_fe == home_network_device_type))
                    {
                        is_registered_ts = TRUE;
                    }
                }

                COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetEnhancedXConnectionGlobalSiTables",
                    "X:%d Type:%d is_registered_ts:%d", xc_core_connections[i].xconnection, xc_core_connections[i].conn_type,
                    is_registered_ts));

                /* Get stock of the current xconnections */
                if ((is_registered_ts == TRUE) &&
                    (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING))
                {
                    live_pcc = &xc_core_connections[i];
                }
                /*CQ:1270863*/
                else if ((is_registered_ts == TRUE) &&
                         (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD) && (num_rec_xconnections < XC_MAX_NUM_RECORD_XCONN))
                {
                    rec_pcc[num_rec_xconnections] = &xc_core_connections[i];
                    num_rec_xconnections++;
                }
                else if (xc_core_connections[i].conn_type == XCONNTYPE_NULL_CONSUMER)
                {
                    null_cons_pcc = &xc_core_connections[i];
                }
                else if((is_registered_ts == TRUE) &&
                       ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)||
                        (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE))
                        && ( num_live_to_vertical_xconnections< XC_MAX_NUM_LIVE_TO_VERTICAL_OR_HORIZONTAL_XCONN ))
                {
                    live_to_vertical_or_horizontal_pcc[num_live_to_vertical_xconnections] = &xc_core_connections[i];
                    num_live_to_vertical_xconnections++;/* array of connections*/
                }

            }
            is_registered_ts = FALSE;
        }

        /* NULL consumer is most preferred */
        if (null_cons_pcc != NULL)
        {
            pcc = null_cons_pcc;
            xconnection = pcc->xconnection;
        }
        else if (num_rec_xconnections != 0)
        {
            /* There is alteast one record xconnection
             * Check if the current common xconnection(in case of REC) is
             * still active and need not be updated */
            current_dbm_xconnection = GetCommonXconnectionNumber();

            /* At this point there can be
             * 1. Recordings alone -> No need to check if any recording is review buffer
             * 2. Live + Recordings -> In this case we need to make sure that review buffer is not used as common
             *                         xconnection as the longivity of review buffer is same as live.  */

            /* Case 1: Recordings alone */
            if (live_pcc == NULL)
            {
                for (rec_xconn_count = 0; rec_xconn_count < num_rec_xconnections; rec_xconn_count++)
                {
                    pcc = rec_pcc[rec_xconn_count];
                    xconnection = pcc->xconnection;

                    if (current_dbm_xconnection == xconnection )
                    {
                        break; /* No need to look further as the current common xconnection is active */
                    }
                }
            }
            else /* Case 2: Live + Recordings */
            {
                for (rec_xconn_count = 0; rec_xconn_count < num_rec_xconnections; rec_xconn_count++)
                {
                    /* Check if this recording is review buffer */
                    if ((XCCheckIfSameSource(live_pcc, rec_pcc[rec_xconn_count], &same_source) == OK) &&
                        (same_source == FALSE))
                    {
                        /* This is not a review buffer */
                        pcc = rec_pcc[rec_xconn_count];
                        xconnection = pcc->xconnection;
                        if (current_dbm_xconnection == xconnection )
                        {
                            break; /* No need to look further as the current common xconnection is active */
                        }
                    }
                }
            }
        }
        /* CR2097774 */
        /* Live Xconnection is third preference */
        else if( live_pcc != NULL )
        {
            pcc = live_pcc;
            xconnection = pcc->xconnection;

        }
        else  /* Live to network is fourth preference */
        {
            if(num_live_to_vertical_xconnections != 0)
            {
                /* Consider first Live to Network Xconnection */
                pcc = live_to_vertical_or_horizontal_pcc[0];
                xconnection = pcc->xconnection;
            }

        }

    }
    COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetEnhancedXConnectionGlobalSiTables", "INTERMEDIATE X:%d", xconnection));

    /* CQ252972:EIT is not acquired using the free tuner when we tune to a third
     * party channel immediately after bootup
     */

    /* If no xconnection of home network service is found and if there is a valid xconnection
     * of thirdparty service available (LIVE or RECORD), use the same for updating the global SI tables
     * if the xconnection is neither in pendining state not destroyed
     */

    if(XCONNECTION_INVALID == xconnection)
    {
        for (i = 0; i < MAX_XCONNECTIONS; i++)
        {
            if ((xc_core_connections[i].state > XC_PENDING) &&
                (xc_core_connections[i].xconnection != xconnection_destroyed))
            {

                /* When HOME_TS_MON_ENHANCEMENT is enabled, on bootup GetHomeTSMonitoringStatus() will return FALSE
                once SI monitoring on HOME_TS is not started. So NULL_CONSUMER x-connection has to be picked out
                manually. */
                /* First Preference NULL consumer Xconnection */
                if ( xc_core_connections[i].conn_type == XCONNTYPE_NULL_CONSUMER )
                {
                    pcc = &xc_core_connections[i];
                    xconnection = xc_core_connections[i].xconnection;
                    break; /* NULL consumer x-connection found. OK to exit the loop. */
                }

                /* Second Preference Live Xconnection */
                if (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING)
                {
                    pcc = &xc_core_connections[i];
                    xconnection = xc_core_connections[i].xconnection;
                    break;
                }

                /* CR2097774 */
                /* Third Preference Record Xconnection or Live to Network Xconnection or Live to Hor Xconnection */
                if ( (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD) ||
                      (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||
                      (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE))

                {
                    pcc = &xc_core_connections[i];
                    xconnection = xc_core_connections[i].xconnection;
                }
            }
        }
    }
    /* Updating IP global xconnection only when producer type is IP Front End.
            In case of Memory FE, it is not required to create common xconn since always seperate tuner is required */
    if((pcc != NULL) &&
       ((pcc->pprod->selected_fe == PDT_IPFRONTEND) /*||
        (pcc->pprod->selected_fe == PDT_MEMORYFRONTEND)*/
       )
      )
    {
        XCupdateIPGlobalXconnection(xconnection);
    }
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    else if(TRUE == IsMultiFrontEndEnabled())
    {
        /* In Hybrid mode, If selected xconn is Non-IP, reset IPGlobalXconnection */
        XCupdateIPGlobalXconnection(XCONNECTION_INVALID);
    }
#endif
    COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetEnhancedXConnectionGlobalSiTables", "FINAL X:%d", xconnection));
    return(xconnection);
}
#endif

/*********************************************************************
 * Function:     XCGetLegacyXConnectionGlobalSiTables
 *
 * Description: Returns the xconnection that has to be used to keep
 *        the global SI tables updated in the DBM. It receives as parameter the
 *        xconnection that is going to be destroyed so it returns a
 *        different one.
 *        Live-viewing xconnection has priority. If there is a live-viewing
 *        xconnection running, this will be used to acquire the common
 *        tables.
 *
 * Parameters:
 *        XCONNECTION: xconnection that is going to be destroyed.
 * Changes:    None
 * Returns: xconnection or XCONNECTION_INVALID otherwise.
 *
 *********************************************************************/
#if !defined(COMMON_XCONNECTION_ENHANCEMENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
static XCONNECTION XCGetLegacyXConnectionGlobalSiTables(XCONNECTION xconnection_destroyed)
{
    UBYTE i;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    USHORT xconn_src_network_id = 0;
    BOOLEAN is_registered_ts = FALSE;
    USHORT xconn_src_ts_id;
    UBYTE j = 0;
    CORE_CONNECTION *pcc = NULL;
    PRODUCER_DEV_TYPE home_network_device_type;
    USHORT vod_network_id = 0;
    BOOLEAN vod_enabled = FALSE;
    BOOLEAN is_home_network = FALSE;

    switch(null_consumer_descriptor.tag)
    {
        case DT_SAT_DELIVERY_SYSTEM:
        default:
            home_network_device_type = PDT_SATFRONTEND;
        break;

        case DT_CABLE_DELIVERY_SYSTEM:
           home_network_device_type = PDT_CABLEFRONTEND;
        break;
#ifndef ENABLE_ISDBTb_SUPPORT
        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
#else
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
#endif /* !ENABLE_ISDBTb_SUPPORT */
            home_network_device_type = PDT_DTTVFRONTEND;
        break;

        case DT_IP_DELIVERY_SYSTEM:
            /* GET - IP  CQ1134276 */
            if( XCGetNumberOfIPFrontends() > 0 )
            {
                home_network_device_type = PDT_IPFRONTEND;
            }
            else
            if( XCGetNumberOfNwfFrontends()  > 0 )
            {
                home_network_device_type = PDT_MEMORYFRONTEND;
            }
            else
            {
                home_network_device_type = PDT_UNSPECIFIED;
            }

        break;
    }

    /* CQ865383: Check if VOD enabled, If yes get the network-id assigned for VOD services */
    if(OK == GetCoreConfigVODNetworkID(&vod_network_id))
    {
        vod_enabled = TRUE;
    }

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
       /* Only Xconnection which is (>=CONFIGURED) can be taken as GlobalSiTableXconn.
           Xconnection which is in Pending should not be considered here */
        if ((xc_core_connections[i].state > XC_PENDING) &&
            (xc_core_connections[i].xconnection != xconnection_destroyed))
        {
            xconn_src_network_id = (USHORT)
                ((xc_core_connections[i].src_cfg.type.event.original_network_id[0] <<8 )
                    |(xc_core_connections[i].src_cfg.type.event.original_network_id[1]));

#ifdef HOME_TS_MON_ENHANCEMENT
            if ((num_of_ts_id_registered > 0) && (GetHomeTSMonitoringStatus()== TRUE))
#else
            if (num_of_ts_id_registered > 0)
#endif /* HOME_TS_MON_ENHANCEMENT */
            {
                xconn_src_ts_id = (USHORT)((xc_core_connections[i].src_cfg.type.event.transport_stream_id[0] << 8 )
                                           |(xc_core_connections[i].src_cfg.type.event.transport_stream_id[1]));
                for (j = 0; j < num_of_ts_id_registered; j++)
                {
                    if (( xconn_src_network_id == registered_home_ts[j].original_network_id ) &&
                        ( xconn_src_ts_id == registered_home_ts[j].transport_stream_id ))
                    {
                        is_registered_ts = TRUE;
                        break;
                    }
                }
            }
            else
            {
#ifndef HOME_TS_MON_ENHANCEMENT
                /* We should force LIVE to be selected as Global SI connection when Home TS monitoring is OFF.
                 * This has to be done regardless of whether we are on Home network or not.
                 * #ifndef is a hack to force it.
                 *
                 * CQ865383: Incase of IP-Frontend, though xconn-src-network-id doesn't match with home-network-id,
                 * we can treat that as registed-ts-xconnection provided it is not a VOD xconnection.
                 */

                /*CQ01254096*/
                is_home_network = IsHomeNetwork(xconn_src_network_id);

                if( (is_home_network == TRUE) ||
                    ( ((PDT_IPFRONTEND == xc_core_connections[i].pprod->selected_fe) ||  (PDT_MEMORYFRONTEND == xc_core_connections[i].pprod->selected_fe))
                     )
                  )
#endif /* HOME_TS_MON_ENHANCEMENT */
                if (vod_enabled ? (xconn_src_network_id != vod_network_id) : TRUE) /*ULive01127017*//* VOD live xconn should never be considered for this */
                {
                    /*Use the xconnection with default frontend only.*/
                    if(xc_core_connections[i].pprod->selected_fe == home_network_device_type)
                    {
                        is_registered_ts = TRUE;
                    }
                }
            }

            if ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING)
                && (is_registered_ts == TRUE))
            { /* Live-viewing found on the registered transponder, no need to look any more */
                pcc = &xc_core_connections[i];
                xconnection = xc_core_connections[i].xconnection;
                break;
            }

            if (
                ( /* CR2097774 */
                  /* Same preference is given to Record and Live to Network Xconnection or Live to Hor Xconnection */
                  ((xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD) ||
                   (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||
                   (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE))
                     &&
                   (is_registered_ts == TRUE)
                 ) ||
                (xc_core_connections[i].conn_type == XCONNTYPE_NULL_CONSUMER))
            {  /* Assigns the xconnection with a front-end on the registered transponder
                * or the home network but it remains looking for live-viewing in case it exits */
                pcc = &xc_core_connections[i];
                xconnection = xc_core_connections[i].xconnection;
            }
        }
        is_registered_ts = FALSE;
    }

    /* CQ252972:EIT is not acquired using the free tuner when we tune to a third
     * party channel immediately after bootup
     */

    /* If no xconnection of home network service is found and if there is a valid xconnection
     * of thirdparty service available (LIVE or RECORD), use the same for updating the global SI tables
     * if the xconnection is neither in pendining state not destroyed
     */

    if(XCONNECTION_INVALID == xconnection)
    {
        for (i = 0; i < MAX_XCONNECTIONS; i++)
        {
            if ((xc_core_connections[i].state > XC_PENDING) &&
                (xc_core_connections[i].xconnection != xconnection_destroyed))
            {
                /* First Preference Thirdparty Live Xconnection */
                if (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING)
                {
                    pcc = &xc_core_connections[i];
                    xconnection = xc_core_connections[i].xconnection;
                    break;
                }

                /* CR2097774 */
                /* Second Preference Thirdparty Record Xconnection or Live to Network Xconnection*/
                if ( (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD) ||
                     (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE)||
                     (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE))
                {
                    pcc = &xc_core_connections[i];
                    xconnection = xc_core_connections[i].xconnection;
                }
            }
        }
    }

    /*
     * CQ865383: We shouldn't choose VOD xconnection for SI Monitoring on any frontend.
     */
    if(NULL != pcc)
    {
        xconn_src_network_id =
        (USHORT)( (pcc->src_cfg.type.event.original_network_id[0]<<8)
                | (pcc->src_cfg.type.event.original_network_id[1]) );

        if((pcc->conn_type != XCONNTYPE_NULL_CONSUMER) &&
           (vod_enabled ? (xconn_src_network_id == vod_network_id) : FALSE)
          )
        {
            xconnection = XCONNECTION_INVALID;
            pcc = NULL;
        }
    }

    /* Updating IP global xconnection only when producer type is IP/Memory Front End*/
    /* GET - IP  CQ1134276 */
    if( (pcc != NULL) &&
        ((pcc->pprod->selected_fe == PDT_IPFRONTEND) ||
         (pcc->pprod->selected_fe == PDT_MEMORYFRONTEND)
        )
      )
    {
        XCupdateIPGlobalXconnection(xconnection);
    }

    return(xconnection);
}
#endif

/*********************************************************************
 * Function: XCSetDvbEventId
 *
 * Description: Updates the event_id for the given xconnection
 *
 * Returns:
 *        OK on success,
 *        NOT_OK if given xconn is not found in the CoreConnections array
 * Changes: None .
 * Parameters:
 *      IN: xconnection
 *      IN: event_id
 *********************************************************************/
STATUS XCSetDvbEventId(XCONNECTION xconnection, USHORT event_id)
{
    UBYTE i;
    STATUS status = NOT_OK;

    XCGetLock();    /* Called by other tasks - we need to lock */

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if (xc_core_connections[i].state > XC_PENDING)
        {
            if (xc_core_connections[i].xconnection == xconnection)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "XCSetDvbEventId",
                                 "xconn %u: current_event_id %u, new_event_id %u",
                                 xconnection, xc_core_connections[i].program_event_id, event_id));

                xc_core_connections[i].program_event_id = event_id;

                status = OK;
                break;
            }
        }
    }

    XCFreeLock();

    return(status); /* will end up here only if xconn was not found */
}

/*********************************************************************
 * Function:     XCGetDvbEventRef
 *
 * Description: returns service ref parameters plus event id
 *       for the given xconn
 *
 * Returns:
 *        OK on success,
 *        NOT_OK if given xconn is not found in the CoreConnections array
 * Changes: None.
 * Parameters:
 *        OUT: *dvb_event_ref
 *      IN: xconnection
 *********************************************************************/
STATUS XCGetDvbEventRef(XCONNECTION xconnection, DVB_EVENT_REF *dvb_event_ref)
{
    UBYTE i;
    STATUS status = NOT_OK;
    XC_FRONTEND_PRODUCER *pprod;

    XCGetLock();    /* Called by other tasks - we need to lock */

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
     if (xc_core_connections[i].state > XC_PENDING)
        {
         if (xc_core_connections[i].xconnection == xconnection)
            {
                pprod = (XC_FRONTEND_PRODUCER *) xc_core_connections[i].pprod;
                dvb_event_ref->event_id = XCGetEventId(&(xc_core_connections[i]));
                dvb_event_ref->service_id = XCGetServiceId(&(xc_core_connections[i]));
                dvb_event_ref->transport_stream_id = pprod->current_service.transport_stream_id;
                dvb_event_ref->original_network_id = pprod->current_service.original_network_id;

                status = OK;
                break;
            }
        }
    }

    XCFreeLock();

    return(status); /* will end up here only if xconn was not found */
}

/*********************************************************************
 * Function: XCGetEventId
 *
 * Description: Simple getter function to return the current event_id
 *              for the given CORE_CONNECTION
 *********************************************************************/
USHORT XCGetEventId(CORE_CONNECTION *pcc)
{
    return pcc->program_event_id;
}

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
/*********************************************************************
 * Function: XCGetServiceId
 *
 * Description: Simple getter function to return the currently tuned
 *              service_id for the given CORE_CONNECTION
 *********************************************************************/
USHORT XCGetServiceId(CORE_CONNECTION *pcc)
{
    return pcc->tuned_service_id;
}
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

/*CQ894170*/
/*********************************************************************
 * Function:     XCGetServiceRef
 *
 * Description: returns service ref parameters for the given xconn. Lock, Unlock introduced
 *              for this function to be called from other modules.
 *
 * Returns:
 *        OK on success,
 *        NOT_OK if given xconn is not found in the CoreConnections array
 * Changes: None.
 * Parameters:
 *        OUT: *serv_ref
 *        IN: xconnection
 *********************************************************************/
STATUS XCGetServiceRef(XCONNECTION xconnection, SERVICE_REF *serv_ref)
{
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;

    XCGetLock();

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        /* if pending and pprod != null then we should have a valid service_ref */
        if (pcc->pprod != NULL)
        {
            GetCurrentServiceRef(pcc, serv_ref);
            status = OK;
        }
    }

    XCFreeLock();

    return(status);
}


/*CQ894170*/
/*********************************************************************
 * Function:     XCIsXconnPendingorMore
 *
 * Description: Checks if the given xconnection is in pending state or more
 *
 * Returns:
 *        returns TRUE if xconnection is in PENDING state or MORE,
 *        False otherwise
 * Changes: None.
 * Parameters:
 *      IN: xconnection
 *********************************************************************/
BOOLEAN XCIsXconnPendingorMore(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc;
    BOOLEAN is_pending = FALSE;

    XCGetLock();

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if(pcc->state >= XC_PENDING)
        {
            is_pending = TRUE;
        }
    }

    XCFreeLock();

    return (is_pending);
}

/*******************************************************************************
 *
 *  Function Name : XCNWGetCaProcessingStatus
 *  Description   : Return the ca process status for filtering ECM's
 *
 *  Parameters    :
 *        xconnection (IN): xconnection
 *        request_control_word_status (OUT): pointer to the ca processing status flag
 *  Changes       : None
 *  Returns       :
 *        OK: if xconnection involving that demux was found
 *        ILLEGAL_PARAMETER: given demux is not being used.
 *
 ******************************************************************************/
STATUS XCNWGetCaProcessingStatus(XCONNECTION xconnection,
                                 BOOLEAN *request_control_word_status)
{
    STATUS ret_status = NOT_OK;

#ifdef ENABLE_IP_ABR_SCRAMBLED
    CORE_CONNECTION *pccon;
    XC_NWFILE_PRODUCER *nwfile_prod = NULL;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;

    if(OK == XCGetCoreConnection(xconnection,&pccon))
    {
        if((pccon->pprod != NULL)&&
           (OK ==  XCGetNwProducerSubType(pccon, &nw_prod_sub_type))&&
           (nw_prod_sub_type == HTTP_ABR_PLAYBACK ))
        {
            nwfile_prod = (XC_NWFILE_PRODUCER *)pccon->pprod;
            *request_control_word_status = nwfile_prod->nw_pb_ca_status_request;
            ret_status = OK;
        }
    }
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : XCGetCoreConnDemux
 *  Description   : Return the COREconnection structure for a given demux device number
 *
 *  Parameters    :
 *        DEVICE_NO (IN): demux device number
 *        CORE_CONNECTION (OUT): Pointer to the relevant COREConnection value
 *  Changes       : None
 *  Returns       :
 *        OK: if xconnection involving that demux was found
 *        ILLEGAL_PARAMETER: given demux is not being used.
 *
 ******************************************************************************/
STATUS XCGetCoreConnDemux(DEVICE_NO demux_device, CORE_CONNECTION **pccon)
{
    USHORT slot;
    STATUS status = ILLEGAL_PARAMETER;

    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if (xc_core_connections[slot].pdemux != NULL)
        {
            if ((xc_core_connections[slot].pdemux->demux_device.dev_no == demux_device) &&
            (xc_core_connections[slot].state >= XC_CONFIGURED) )
            {
                *pccon = xc_core_connections + slot;
                status = OK;
                break;
            }
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCCheckIfXConnIsAllowed
 *  Description   : To check if a new xconnection is allowed to be established.
 *
 *  Parameters    :
 *        XCONNTYPE: xconnection type to be checked.
 *  Changes       : None
 *  Returns       :
 *        OK: requested xconnection can be established if there are enough resouces.
 *        NOT_OK: requested xconnection is not allowed (XTV requirements).
 *
 ******************************************************************************/
static STATUS XCCheckIfXConnIsAllowed(XCONNTYPE conn_type)
{
    STATUS status = OK;
    ULONG i;
    ULONG xconn_established = 0;

    conn_type = conn_type;  /*To remove Lint warning 715*/
    /* We used to stop 2SR in this function but that's not necessary
    any more for XTV Phase 2. All xconnections are allowed if the necessary
    resources are available */

    for (i=0; i<MAX_XCONNECTIONS; i++)
    {
        if (xc_core_connections[i].state > XC_PENDING)
        {
            xconn_established++;
        }
    }

    /* It also checks if number of established xconnection is the maximum */
    if (xconn_established == MAX_OPEN_XCONNECTIONS)
    {
        status = NOT_OK;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCCheckIfPendingXConnIsAllowed
 *  Description   : To check if a xconnection is allowed to be pending
 *
 *  Parameters    :
 *        XLOCATOR*: info of source.
 *        XLOCATOR*: info of destination.
 *        XCONNTYPE conn_type
 *  Changes       : None
 *  Returns       :
 *        OK: requested xconnection can be pending.
 *        NOT_OK: requested xconnection is not allowed to be pending (XTV requirements).
 *
 ******************************************************************************/
static STATUS XCCheckIfPendingXConnIsAllowed(const XLOCATOR *src_cfg, const XLOCATOR *dest_cfg,
                                      XCONNTYPE conn_type)
{
    STATUS status = OK;
    USHORT i;
    PRODUCER_DEV_TYPE device_type;

    /* Only one pending xconnection is allowed per not available resource.
    RES_CONFIGURED resources are processed as RES_IN_USE, so in a non IN_USE
    resource, one xconnection can configure that resource and other can be
    pending on it.
    Only one pending background recording is allowed.*/


    XCGetDeviceTypeFromXLocator(src_cfg, &device_type);


    /* Check producer */
    switch(src_cfg->type.event.tag & 0xF0)
    {
        case XLOCATOR_TYPE_EVENT_DVB_SI:
            if (device_type == PDT_SATFRONTEND)
            {
                if (xc_pending_on_sat_frontend >= XCGetNumberOfConnectedSatFrontends())
                {
                    status = NOT_OK;
                }
            }
            else if (device_type == PDT_CABLEFRONTEND)
            {
                if (xc_pending_on_cable_frontend >= XCGetNumberOfConnectedCableFrontends())
                {
                    status = NOT_OK;
                }
            }
            else if (device_type == PDT_DTTVFRONTEND)
            {
                if (xc_pending_on_dtt_frontend >= XCGetNumberOfConnectedDTTFrontends())
                {
                    status = NOT_OK;
                }
            }
            /* GET - IP  CQ1134276 */
            else if (device_type == PDT_IPFRONTEND)
            {
                if (xc_pending_on_ip_frontend >= XCGetNumberOfIPFrontends())
                {
                    status = NOT_OK;
                }
            }
            else if (device_type == PDT_MEMORYFRONTEND)
            {
                if (xc_pending_on_nwf_frontend >= XCGetNumberOfNwfFrontends())
                {
                    status = NOT_OK;
                }
            }
            break;

        case XLOCATOR_TYPE_FILE:
            if (xc_pending_on_play_file >= XCGetNumberOfPlayFiles())
            {
                status = NOT_OK;
            }
            break;

        default:
            break;
    }

    /* Check consumer */
    switch (dest_cfg->type.file.tag & 0xF0)
    {
        case XLOCATOR_TYPE_FILE:
            if (xc_pending_on_record_file >= XCGetNumberOfRecordFiles())
            {
                status = NOT_OK;
            }
            break;
        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
        case XLOCATOR_TYPE_CONTEXT:
            /* only one xconn can be pending in each specific decoder */
            if (xc_pending_on_context[dest_cfg->type.context.context_id] == 1)
            {
                status = NOT_OK;
            }
            break;

        default:
            break;
    }

    /* Check no more than one background recording pending */
    if (conn_type == XCONNTYPE_SCHEDULED_RECORD)
    {
        for (i=0; i<MAX_XCONNECTIONS; i++)
        {
            if ((xc_core_connections[i].state == XC_PENDING) &&
                (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD))
            {
                status = NOT_OK;
            }
        }

    }

    /* Note: no pending xconn are used with NULL-consumer, so it is not checked here */

    return(status);
}

#ifdef ENABLE_USB_FRONTEND_SUPPORT
/*******************************************************************************
 *
 *  Function Name : XCCheckIfPendingXConnIsAllowedWithUSBFESupport
 *  Description   : To check if a xconnection is allowed to be pending even if USB device is not available
 *  Parameters    :
 *  XLOCATOR*     : info of source.
 *  XLOCATOR*     : info of destination.
 *  XCONNTYPE     : conn_type
 *  Changes       : None
 *  Returns       :
 *        OK: requested xconnection can be pending.
 *        NOT_OK: requested xconnection is not allowed to be pending (XTV requirements).
 *
 ******************************************************************************/
static STATUS XCCheckIfPendingXConnIsAllowedWithUSBFESupport(const XLOCATOR *src_cfg, const XLOCATOR *dest_cfg,
                                                                                                                                XCONNTYPE conn_type)
{
   USHORT loop_dx = 0;
    STATUS status    = OK;
    PRODUCER_DEV_TYPE device_type = PDT_UNSPECIFIED;

    /*  Only one pending xconnection is allowed per not available resource.
        RES_CONFIGURED resources are processed as RES_IN_USE, so in a non IN_USE
        resource, one xconnection can configure that resource and other can be
        pending on it. Only one pending background recording is allowed.
    */

    XCGetDeviceTypeFromXLocator(src_cfg, &device_type);

    /* Check producer */
    switch(src_cfg->type.event.tag & 0xF0)
    {
        case XLOCATOR_TYPE_EVENT_DVB_SI:
            if (device_type == PDT_SATFRONTEND)
            {
                if (xc_pending_on_sat_frontend >= XCGetNumberOfConnectedSatFrontends())
                {
                     if ((XCCheckTunerExists(device_type) == OK) || (xc_pending_on_sat_frontend >= MAX_XCONNECTION_PENDING_ON_USB_FRONTEND))
                    {
                        status = NOT_OK;
                    }
                }
            }
            else if (device_type == PDT_CABLEFRONTEND)
            {
                if (xc_pending_on_cable_frontend >= XCGetNumberOfConnectedCableFrontends())
                {
                     if ( (XCCheckTunerExists(device_type) == OK) || (xc_pending_on_cable_frontend >= MAX_XCONNECTION_PENDING_ON_USB_FRONTEND))
                    {
                        status = NOT_OK;
                    }
                }
            }
            else if (device_type == PDT_DTTVFRONTEND)
            {
                if (xc_pending_on_dtt_frontend >= XCGetNumberOfConnectedDTTFrontends())
                {
                     if ( (XCCheckTunerExists(device_type) == OK) || (xc_pending_on_dtt_frontend >= MAX_XCONNECTION_PENDING_ON_USB_FRONTEND))
                    {
                        status = NOT_OK;
                    }
                }
            }
            /* GET - IP  CQ1134276 */
            else if (device_type == PDT_IPFRONTEND)
            {
                if (xc_pending_on_ip_frontend >= XCGetNumberOfIPFrontends())
                {
                     if ( (XCCheckTunerExists(device_type) == OK) || (xc_pending_on_ip_frontend >= MAX_XCONNECTION_PENDING_ON_USB_FRONTEND))
                    {
                        status = NOT_OK;
                    }
                }
            }
            else if (device_type == PDT_MEMORYFRONTEND)
            {
                if (xc_pending_on_nwf_frontend >= XCGetNumberOfNwfFrontends())
                {
                    if ( (XCCheckTunerExists(device_type) == OK) || (xc_pending_on_nwf_frontend >= MAX_XCONNECTION_PENDING_ON_USB_FRONTEND))
                    {
                        status = NOT_OK;
                    }
                }
            }
            break;

        case XLOCATOR_TYPE_FILE:
            if (xc_pending_on_play_file >= XCGetNumberOfPlayFiles())
            {
                    if ( (XCCheckTunerExists(device_type) == OK) || (xc_pending_on_play_file >= MAX_XCONNECTION_PENDING_ON_USB_FRONTEND))
                    {
                        status = NOT_OK;
                    }
            }
            break;

        default:
            break;
    }

    /* Check consumer */
    switch (dest_cfg->type.file.tag & 0xF0)
    {
        case XLOCATOR_TYPE_FILE:
            if (xc_pending_on_record_file >= XCGetNumberOfRecordFiles())
            {
                status = NOT_OK;
            }
            break;

        case XLOCATOR_TYPE_DECODER:
            /* only one xconn can be pending in each specific decoder */
            if (xc_pending_on_context[dest_cfg->type.context.context_id]== 1)
            {
                status = NOT_OK;
            }
            break;

        default:
            break;
    }

    /* Check no more than one background recording pending */
    if (conn_type == XCONNTYPE_SCHEDULED_RECORD)
    {
        for (loop_dx = 0;  loop_dx < MAX_XCONNECTIONS;  loop_dx++)
        {
            if ((xc_core_connections[loop_dx].state        == XC_PENDING)  &&
                (xc_core_connections[loop_dx].conn_type == XCONNTYPE_SCHEDULED_RECORD))
            {
                status = NOT_OK;
            }
        }
    }
    /* Note: no pending xconn are used with NULL-consumer, so it is not checked here */
    return(status);
}
#endif

#if !defined(COMMON_XCONNECTION_ENHANCEMENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : XCCheckServiceGrpDiscovery
 *  Description   : Check all the xconnections and if any live/rec is pending
 *                  and if SGD is in progress destroy the SGD xconnection and
 *                  allow live/rec to continue.
 *
 *
 *  Parameters    : None.
 *  Changes       : xconn, pprod, demux, pcons arrays.
 *  Returns       : None.
 *
 ******************************************************************************/

static void XCCheckServiceGrpDiscovery()
{

    UBYTE indx;
    BOOLEAN sgd_in_progress = FALSE;
    XCONNECTION sgd_xconnection = XCONNECTION_INVALID;
    PRODUCER_DEV_TYPE sgd_prod_type = PDT_UNSPECIFIED;        /* the producer for SGD */
    PRODUCER_DEV_TYPE pending_prod_type = PDT_UNSPECIFIED;    /* the producer on which xconn pending */

    /* Here we check for all xconnections to find whether any Live or record
       xconnections are in pending state and also a SGD xconn has been established
       and we destroy the SGD only if the pending xconn is pending on the
       same FE type as that of Service Group Discovery Xconn */

    for (indx = 0; indx < MAX_XCONNECTIONS; indx++)
    {
        /* Traverse through the loop to find the required information */

        if (((xc_core_connections[indx].conn_type == XCONNTYPE_LIVE_VIEWING ||
              xc_core_connections[indx].conn_type == XCONNTYPE_SCHEDULED_RECORD)
              &&(xc_core_connections[indx].state == XC_PENDING)) ||
             ((xc_core_connections[indx].conn_type == XCONNTYPE_SERVICE_GROUP_DISCOVERY) &&
              (xc_core_connections[indx].state > XC_PENDING))
              )
        {
            if(xc_core_connections[indx].conn_type == XCONNTYPE_SERVICE_GROUP_DISCOVERY)
            {
                 sgd_in_progress = TRUE;
                 sgd_prod_type = xc_core_connections[indx].pprod->selected_fe;
                 sgd_xconnection = xc_core_connections[indx].xconnection;
            }
            /*check if the xconnection is pending on producer*/
            else if(NULL == xc_core_connections[indx].pprod)
            {
                 /* if it is not type SGD and in pending store the pending FE type */
                 XCGetDeviceTypeFromXLocator(&xc_core_connections[indx].src_cfg, &pending_prod_type);
            }
        }
        /* check of SGD is in progress and if there is a pending xconn then
           check if the FE type of pending xconn and SGD are same */
        if((sgd_in_progress == TRUE) && (sgd_prod_type == pending_prod_type))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,
                              INS_FILE_LINE,
                              "XCCheckServiceGrpDiscovery",
                              "Destroying SGD Xconnection"));

             /* SGD is in progress and another XCONN of the same FE is in pending state
                so destroy the SGD */
            XCDestroySGDXconn(sgd_xconnection);
            break;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : XCDestroySGDXconn
 *  Description   : Destroys the SGD xconn forcibly in order to
 *                  release the resources for some pending live or rec xconnection.
 *
 *
 *  Parameters    : sgd_xconnection - xconn no. for the SGD
 *  Changes       : xconn, pprod, demux, pcons arrays.
 *  Returns       : None.
 *
 ******************************************************************************/
static void XCDestroySGDXconn(XCONNECTION sgd_xconnection)
{

    CORE_CONNECTION *pnc = NULL;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDestroySGDXconn","Destroying SGD xconn"));

    (void)XCSendEventsOnDestruction(sgd_xconnection);

    if (XCGetCoreConnection(sgd_xconnection, &pnc) == OK)
    {
        (void)XCStopXconnection(pnc,pnc->state);

#ifdef ENABLE_MHC_SUPPORT
        /* Here XCONN_STOP_RESULT_ERROR_UNKNOWN denotes that the xconnection was stopped
           due to the unavailability of resources or they were forcibly released */

        for(client_index = 0; client_index < pnc->client_list.num_clients; client_index++)
        {
            if(NULL != (pnc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
            {
                (void)(*pnc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(sgd_xconnection, XCONN_STOP_RESULT_ERROR_UNKNOWN);
            }
        }
#else
        if(NULL != (pnc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
        {
            (void)(*pnc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(sgd_xconnection, XCONN_STOP_RESULT_ERROR_UNKNOWN);
        }
#endif

        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          "XCDestroySGDXconn",
                          "Notify stopped %d xconn reason XCONN_STOP_RESULT_ERROR_UNKNOWN", sgd_xconnection));

#ifdef VG_SESSION_SUPPORT
         VGSS_CloseVGSession(pnc);
#endif /* VG_SESSION_SUPPORT */

        (void)XCDestroyXConnection(pnc);

        /* Here by calling the notify_disconnected handler we notify the application about the SGD status that was
           set by the xconn_notify_stopped handler */
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pnc->client_list.num_clients; client_index++)
        {
            if(NULL != (pnc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected))
            {
              (void)(*pnc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_disconnected)(sgd_xconnection, XCONN_DISCONNECT_RESULT_OKAY);
            }
        }
#else
        if(NULL != (pnc->notification_functions.xconn_notify_handler.xconn_notify_disconnected))
        {
            (void)(*pnc->notification_functions.xconn_notify_handler.xconn_notify_disconnected)(sgd_xconnection,XCONN_DISCONNECT_RESULT_OKAY);
        }
#endif

        XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          "XCDestroySGDXconn",
                          "Notify disconnected %d xconn reason XCONN_DISCONNECT_RESULT_OKAY", sgd_xconnection));

    }
}
#endif /* COMMON_XCONNECTION_ENHANCEMENT */

/*CQ1489956-Implementation of Multi-switch handling in Core for TrueVision project*/
/*******************************************************************************
 *
 *  Function Name : XCCheckForNullConsumerCreationWithLNBNo
 *  Description   : To check the null consumer has to be created or not with LNB no.
 *
 *
 *  Parameters    : prod_no
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
 BOOLEAN XCCheckForNullConsumerCreationWithLNBNo(DEVICE_NO prod_no)
{
    UBYTE selected_lnb;
    UBYTE null_cons_lnb;
    UBYTE null_cons_lnb_22khz = (UBYTE)FALSE;
    UBYTE selected_lnb_22khz = (UBYTE)FALSE;
    BOOLEAN is_null_consumer_creation = TRUE;
    BOOLEAN tuner_loop_through_status;
    PRODUCER_DEV_TYPE home_network_device_type;
    DEVICE_NO num_producers = 0;
    XC_PRODUCER *pprod = NULL;
    ULONG frequency = 0;

    if(OK == XCGetHomeNetworkDeviceData(&home_network_device_type, &num_producers))
    {
        tuner_loop_through_status = GetTunerLoopThroughStatus();

        if((tuner_loop_through_status == (BOOLEAN)TRUE) &&
           (home_network_device_type == PDT_SATFRONTEND) &&
           (num_producers > 1))
        {
            frequency = (ConvertBCD(null_consumer_descriptor.network.satellite.frequency) * 10);

            if(GetLNBNumber(null_consumer_descriptor.network.satellite.orbital_position,
                            null_consumer_descriptor.network.satellite.west_east_flag,
                            frequency,
                            &null_cons_lnb) == OK)
            {
               null_cons_lnb_22khz = GetLnb22khzToneSelection(null_cons_lnb, frequency);

               XCGetProducerByProdNo(prod_no, PDT_SATFRONTEND, &pprod);

               frequency = (ConvertBCD(((XC_FRONTEND_PRODUCER*)pprod)->current_service.delivery.network.satellite.frequency)* 10);
               selected_lnb = GetLNBNoByProd(prod_no);
               selected_lnb_22khz  = GetLnb22khzToneSelection(selected_lnb, frequency);

               if((selected_lnb != null_cons_lnb) ||
                  (((XC_FRONTEND_PRODUCER*)pprod)->current_service.delivery.network.satellite.polarisation != null_consumer_descriptor.network.satellite.polarisation) ||
                  (selected_lnb_22khz != null_cons_lnb_22khz))
               {
                   is_null_consumer_creation = FALSE;
               }
            }
            else
            {
                is_null_consumer_creation = FALSE;
            }
        }
    }
    else
    {
        is_null_consumer_creation = FALSE;
    }

    return is_null_consumer_creation;
}

/*******************************************************************************
 *
 *  Function Name : XCGetHomeNetworkDeviceData
 *  Description   : Returns the home network device type and number.
 *
 *  Parameters    : PRODUCER_DEV_TYPE *home_network_device_type
 *                : DEVICE_NO *home_device_number
 *  Changes       : *home_network_device_type, *home_device_number
 *  Returns       :Nothing

 ******************************************************************************/

static STATUS XCGetHomeNetworkDeviceData(PRODUCER_DEV_TYPE *home_network_device_type, DEVICE_NO *home_device_number)
{
    STATUS status = OK;

    switch(null_consumer_descriptor.tag)
    {
       /*
        * Home Network device type is found using tag present in null consumer
        * Find the number of home network device using shim capability
        */
        case DT_CABLE_DELIVERY_SYSTEM:
           *home_network_device_type = PDT_CABLEFRONTEND;
           *home_device_number =  XCGetNumberOfConnectedCableFrontends();
        break;

#ifndef ENABLE_ISDBTb_SUPPORT
        case DT_TERRESTRIAL_DELIVERY_SYSTEM:
        case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
#else
        case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
#endif /* !ENABLE_ISDBTb_SUPPORT */

            *home_network_device_type = PDT_DTTVFRONTEND;
            *home_device_number =  XCGetNumberOfConnectedDTTFrontends();
        break;

        case DT_IP_DELIVERY_SYSTEM:
            /* GET - IP CQ1134276 */
            if( XCGetNumberOfIPFrontends() > 0 )
            {
                *home_network_device_type = PDT_IPFRONTEND;
                *home_device_number = XCGetNumberOfIPFrontends();


            }
            else
            if( XCGetNumberOfNwfFrontends() > 0 )
            {
                *home_network_device_type = PDT_MEMORYFRONTEND;
                *home_device_number = XCGetNumberOfNwfFrontends();
            }

            /* GET - IP CQ1134276 */
        break;

        case DT_RESERVED_0:
            status = NOT_OK;
        break;

        case DT_SAT_DELIVERY_SYSTEM:
        default:
            *home_network_device_type = PDT_SATFRONTEND;
            *home_device_number =  XCGetNumberOfConnectedSatFrontends();
        break;
    }

    return status;
}


#ifdef COMMON_XCONNECTION_ENHANCEMENT
/*******************************************************************************
 *
 *  Function Name : XCCheckPendingXconnections
 *  Description   : Returns TRUE if there are any pending xconnections.
 *
 *  Parameters    : null_present - Whether there's a NULL consumer x-connection
 *                :                in system
 *                : null_front_end_number - Device number of front end that is
 *                :                         allocated to this NULL x-conn.
 *  Changes       : None.
 * Returns        : TRUE - If there are any pending xconnections.
 *                : FALSE - If there are no pending xconnections.
 *
 ******************************************************************************/

static BOOLEAN XCCheckPendingXconnections( BOOLEAN null_present, DEVICE_NO null_frontend_number )
{
    UBYTE xconn_count;
    PRODUCER_DEV_TYPE home_network_device_type;
    DEVICE_NO home_device_number;
    UBYTE total_pending_xconnections = 0;
    BOOLEAN pending_xconnection = FALSE;
    CORE_CONNECTION *live_pcc[4] = {NULL, NULL, NULL, NULL};
    UBYTE pending_live_xconnections = 0;

    /* Get the home device information */
    XCGetHomeNetworkDeviceData(&home_network_device_type, &home_device_number);

    for (xconn_count = 0; xconn_count < MAX_XCONNECTIONS; ++xconn_count)
    {
        if(xc_core_connections[xconn_count].conn_type == XCONNTYPE_LIVE_VIEWING ||
           xc_core_connections[xconn_count].conn_type == XCONNTYPE_SCHEDULED_RECORD ||
           xc_core_connections[xconn_count].conn_type == XCONNTYPE_SERVICE_GROUP_DISCOVERY ||
           xc_core_connections[xconn_count].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE ||
           xc_core_connections[xconn_count].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE) /* CR2097774 */
        {
            if (xc_core_connections[xconn_count].state == XC_PENDING)
            {
                /* The xconnection should be pending on home device */
                if ( TRUE == XCIsXconnPendingOnNullConsFrontend ( &xc_core_connections[xconn_count],
                     home_network_device_type,
                     null_present,
                     null_frontend_number) )
                {
                    total_pending_xconnections++;
                }
            }

            /* In case of channel zapping, the new live xconnection is configured before the old live
             * xconnection is destroyed. At this moment, there will be 2 live xconnections with one
             * in RUNNING and another in PENDING state because of non availability of decoder.
             * During this transition state, NULL consumer should not be destroyed */

            /* CQ896286: When fast channel zaps happens, total live xconnection count was becoming > 2.
               More than 2 connections info were copied into live_pcc array of 2 elements leading to
               stack corruption. Refer CQ896286 details for more info. */
            if ((xc_core_connections[xconn_count].conn_type == XCONNTYPE_LIVE_VIEWING) &&
                (xc_core_connections[xconn_count].state == XC_PENDING))
            {
                if(pending_live_xconnections < MAX_ACTIVE_LIVE_XCONNECTIONS)
                {
                    live_pcc[pending_live_xconnections] = &xc_core_connections[xconn_count];
                    pending_live_xconnections++;
                }
                else
                {
                    COMMON_XCONN_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCCheckPendingXconnections", "More than 4 pending live xconnections present"));
                }
            }
        }
    }
    if (total_pending_xconnections == 0)
    {
        /* No pending xconnections */
        pending_xconnection = FALSE;
    }
    /*ULive01715041:Handling PIP feature with common xconnection enhancement feature*/
    else if (pending_live_xconnections == total_pending_xconnections) /* only live is pending and no other xconnections are pending */
    {
        for(xconn_count = 0; xconn_count < pending_live_xconnections; xconn_count++)
        {
            if(live_pcc[xconn_count]->xconnection == CONTEXT_GetXconnection((CONTEXT_ID)(live_pcc[xconn_count]->dest_cfg.type.context.context_id)))
            {
                COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCCheckPendingXconnections", "PENDING LIVE XCONN TRUE!!!"));
                pending_xconnection = TRUE;
                break;
            }
        }
    }
    else
    {
        /* In all other cases NULL consumer should be destroyed */
        pending_xconnection = TRUE;
    }

    COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCCheckPendingXconnections", "PENDING:%d pending_total_live:%d total_pending:%d",
        pending_xconnection, pending_live_xconnections, total_pending_xconnections));

    return(pending_xconnection);
}

/*******************************************************************************
 *
 *  Function Name : XCIsTunerFreeForNull
 *  Description   : Returns TRUE if there is a free tuner for NULL consumer
 *                   x-connection.
 *
 *  Parameters    : None.
 *  Changes       : None.
 *  Returns       : TRUE - If there is a free tuner.
 *                : FALSE - If there are no free tuners.
 ******************************************************************************/
static BOOLEAN XCIsTunerFreeForNull(void)
{
    PRODUCER_DEV_TYPE home_network_device_type;
    DEVICE_NO num_producers = 0;
    BOOLEAN ret_value = FALSE;

    if(OK == XCGetHomeNetworkDeviceData( &home_network_device_type, &num_producers))
    {
        ret_value = RESIsTunerFreeForNULL(home_network_device_type);
    }

    return ret_value;
}

/*******************************************************************************
 *
 *  Function Name : XCCheckForNullConsumerDestruction
 *  Description   : Checks if NULL consumer should be destroyed and if
 *                : necessary destroyes it.
 *
 *  Parameters    : pnc - Pointer to NULL consumer index in xc_core_connections.
 *                : reference_xconnection - holds the final result of NULL check
 *                :                         and destruction afterwards.
 *                : null_present - Whether there's a NULL consumer x-connection
 *                :                in system
 *                : null_front_end_number - Device number of front end that is
 *                :                         allocated to this NULL x-conn.
 *  Changes       : None.
 *  Returns       : OK

 ******************************************************************************/
static STATUS XCCheckForNullConsumerDestruction(CORE_CONNECTION *pnc,
                                             XCONNECTION *reference_xconnection,
                                             DEVICE_NO null_front_end_number )
{
    XCONNECTION xconnection;
    XCONNTYPE   xconn_type = XCONNTYPE_INVALID;

    xconnection = pnc->xconnection;

    /* Null consumer needs to be destroyed in 2 cases:
        1. There is a pending xconnection and no lower priority monitored XCON releasing
        2. Null consumer is no longer on home TS.
     */

    if (((XCCheckPendingXconnections( TRUE, null_front_end_number ) == TRUE)
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
          && (XFALSE == SVM_XCON_RESMON_AnyMonitorXconReleasing())
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
        ) || /* Case 1 */
        (
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
        (is_ipc_sw_dld_enabled == FALSE) &&
#endif
#ifdef ENABLE_HOME_TS_UPDATE
        (g_null_descriptor_updated == FALSE) &&
#endif /*ENABLE_HOME_TS_UPDATE*/
        (num_of_ts_id_registered > 0) && /* Case 2 */
        (IsNullConsumerOnRegisteredTS() == FALSE)))
    {
        (void)XCSendEventsOnDestruction(xconnection);

        if (XCGetCoreConnection(xconnection, &pnc) == OK)
        {
#ifdef VG_SESSION_SUPPORT
             VGSS_CloseVGSession(pnc);
#endif /* VG_SESSION_SUPPORT */
            /* store the xconn_type to pass it to MHC */
            xconn_type = pnc->conn_type;
            (void)XCStopXconnection(pnc,pnc->state);
            (void)XCDestroyXConnection(pnc);

#ifdef ENABLE_MHC_SUPPORT
            MHC_CONN_Notify_ServiceChange(xconnection,NOT_OK, xconn_type);
#endif
            xconnection = XCONNECTION_INVALID;

            COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCCheckForNullConsumerDestruction", "Null consumer DESTROYED"));
        }
    }

    *reference_xconnection = xconnection;

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : XCCheckForNullConsumerDestruction
 *  Description   : Checks if NULL consumer should be created and if
 *                : possible creates it.
 *
 *  Parameters    : pnc - Pointer to NULL consumer index in xc_core_connections.
 *                : reference_xconnection - holds the final result of NULL check
 *                :                         and destruction afterwards.
 *                : null_present - Whether there's a NULL consumer x-connection
 *                :                in system
 *                : null_front_end_number - Device number of front end that is
 *                :                         allocated to this NULL x-conn.
 *  Changes       : None.
 *  Returns       : STATUS

 ******************************************************************************/
STATUS XCCheckForNullConsumerCreation(XCONNECTION *reference_xconnection)
{
    STATUS status = OK;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    CORE_CONNECTION *pnc = NULL;

    /* NULL consumer is created if 2 conditions are satisfied
        1. No pending xconnections
        2. there is a free tuner
     */

    if (XCCheckPendingXconnections( FALSE, INVALID_FRONTEND_NUM ) == FALSE)
    {
        if(XCIsTunerFreeForNull() == TRUE) /* There may not be pending xconnections but tuner may not be free */
        {
            if (XCRequestConfigureXConnection(XCONNTYPE_NULL_CONSUMER,
                                              (XCONNID) NULL_XCONN_ID,
                                              &xc_null_src_xlocator,
                                              &xc_null_dest_xlocator,
                                              &xconnection,
                                              XCONNECTION_INVALID) == OK)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckForNullConsumerCreation", "Config NULL 1"));

                status = XCCreateNullConsumer(xconnection);

                /*
                 * 1. For HARDWARE_RESTRICTION & PARAMETER_ERROR, though
                 *    the actual tuning hasnt happened, the resources are configured
                 *    and hence this xconnection should not be destroyed.
                 * 2. It can inturn be re-used to tune by giving other params.
                 * 3. Hence the conditions are checked before deleting the
                 *    NULL_CONSUMER xconnection.
                 * 4. If the status is anyhting other than the above 3, it means no
                 *    resources are available and hence the null consumer xconnection
                 *    must be destroyed and NOT_OK status is returned to the caller.
                 */

                if ( status != OK )
                {
                    if( ( status != HARDWARE_RESTRICTION ) &&
                        ( status != PARAMETER_ERROR ) )
                    {
                        if (XCGetCoreConnection(xconnection, &pnc) == OK)
                        {
#ifdef VG_SESSION_SUPPORT
                             VGSS_CloseVGSession(pnc);
#endif /* VG_SESSION_SUPPORT */
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckNullConsumer", "Free 1 (null)"));
                            (void)XCStopXconnection(pnc,pnc->state);
                            (void)XCDestroyXConnection(pnc);
                            xconnection = XCONNECTION_INVALID;
                            status = NOT_OK;
                        }
                    }
                }
                else
                {
                    COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCCheckForNullConsumerCreation", "Null consumer CREATED"));
                }
            }
        }
    }

    *reference_xconnection = xconnection;
    return (status);
}

/* STATUS XCCheckNullConsumer(XCONNECTION *reference_xconnection)
   This function is moved out of the project define with new name XCCheckEnhancedNullConsumer,
   which is called from new wrapper api XCCheckNullConsumer defined in this file */

#else

/* STATUS XCCheckNullConsumer(XCONNECTION *reference_xconnection)
   This function is moved out of the project define with new name XCCheckLegacyNullConsumer,
   which is called from new wrapper api XCCheckNullConsumer defined in this file */

#endif /* COMMON_XCONNECTION_ENHANCEMENT */

/*******************************************************************************
 *
 *  Function Name : XCCheckNullConsumer
 *  Description   : Based on the COMMON_XCONNECTION_ENHANCEMENT, invokes
                  : either XCCheckEnhancedNullConsumer or
                  : XCCheckLegacyNullConsumer.
 *
 *  Parameters    : reference_xconnection - holds the final result of NULL consumer
                  : check.
 *  Changes       : *reference_xconnection.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS XCCheckNullConsumer(XCONNECTION *reference_xconnection)
{
    STATUS status = ERROR;

#if defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
    USHORT installation_mode = INVALID_MODE;

    status = APIGetInstallationMode(&installation_mode);
    if(IPMC_OTT_MODE != installation_mode)
    {
        status = XCCheckLegacyNullConsumer(reference_xconnection);
    }
    else
    {
        status = XCCheckEnhancedNullConsumer(reference_xconnection);
    }
#elif defined(COMMON_XCONNECTION_ENHANCEMENT)
    status = XCCheckEnhancedNullConsumer(reference_xconnection);
#else
    status = XCCheckLegacyNullConsumer(reference_xconnection);
#endif

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCCheckEnhancedNullConsumer
 *  Description   : This function is called in following cases
                    1. New xconenction is configured/created: In this case it is
                    checked whether NULL consumer can continue to exist or it
                    should be destoyed. If it needs to be destroyed, it is destroyed.
                    2. Old xconnection is destroyed: It this case it is checked whether
                    NULL consumer needs to be created and if required it is created.
                    3. Home TS xconnection is required: Any feature that requires
                    explicit creation of NULL consumer.
 *
 *  Parameters    : reference_xconnection - holds the final result of NULL consumer
                    check.
 *  Changes       : *reference_xconnection.
 *  Returns       : STATUS

 ******************************************************************************/
#ifdef COMMON_XCONNECTION_ENHANCEMENT
static STATUS XCCheckEnhancedNullConsumer(XCONNECTION *reference_xconnection)
{
    STATUS status = OK;
    UBYTE xconn_count;
    CORE_CONNECTION *pnc = NULL;
    DEVICE_NO null_front_end_number = INVALID_FRONTEND_NUM; /* 255 is invalid for front_end device number */

    /* Check if there is a NULL consumer */
    for (xconn_count = 0; xconn_count < MAX_XCONNECTIONS; ++xconn_count)
    {
        if((xc_core_connections[xconn_count].conn_type == XCONNTYPE_NULL_CONSUMER) &&
           (xc_core_connections[xconn_count].state >= XC_PENDING))
        {
            pnc = &xc_core_connections[xconn_count];
            /* Since NULL x-connection cannot be pending, this front_end device number SHALL be valid */
            null_front_end_number = xc_core_connections[xconn_count].pprod->prod_device.dev_no;
            break;
        }
    }

    if (pnc != NULL)
    {
        /* Check if this null consumer needs to be destroyed */
        COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCCheckEnhancedNullConsumer", "NULL present. Check for DESTRUCTION"));
        status = XCCheckForNullConsumerDestruction( pnc, reference_xconnection, null_front_end_number );
    }
    else
    {
        /* Check if the null consumer can be created */
        COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCCheckEnhancedNullConsumer", "NULL absent. Check for CREATION"));
        status = XCCheckForNullConsumerCreation( reference_xconnection );
    }

    COMMON_XCONN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCCheckEnhancedNullConsumer", "EXIT reference_xconnection:%d status:%d",
        *reference_xconnection, status));

    return(status);
}
#endif

/*******************************************************************************
 *
 *  Function Name : XCCheckLegacyNullConsumer
 *  Description   : Check all the xconnections opened in case a NULL-consumer
 *                    has to be established.
 *
 *  Parameters    : None.
 *  Changes       : xconn, pprod, demux, pcons arrays.
 *  Returns       : None.
 *
 ******************************************************************************/
#if !defined(COMMON_XCONNECTION_ENHANCEMENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
static STATUS XCCheckLegacyNullConsumer(XCONNECTION *reference_xconnection)
{
    BOOLEAN null_consumer = FALSE;
    BOOLEAN frontend_xconnection = FALSE;
    BOOLEAN home_network_xconnection = FALSE;
    BOOLEAN pending_xconnection = FALSE;
    BOOLEAN sgd_xconnection = FALSE; /*to hold whether a SGD xconn is present and established */
    XCONNECTION xconnection = XCONNECTION_INVALID;
    ULONG i;
    CORE_CONNECTION *pnc;
    USHORT xconn_src_network_id = 0;
    USHORT xconn_src_ts_id = 0;
    UBYTE j = 0;
    STATUS status = OK;
    PRODUCER_DEV_TYPE home_network_device_type=PDT_UNSPECIFIED;
    DEVICE_NO home_device_number=0;
    USHORT vod_network_id = 0;
    BOOLEAN vod_enabled = FALSE;
    BOOLEAN tune_home_network = FALSE;
    BOOLEAN is_null_consumer_creation = TRUE;
    XCONNTYPE   xconn_type = XCONNTYPE_INVALID;

/*
    FOR hybrid tuner support we consider only default frontend.
    hence we number of frontends is also considered to be in
    default frontend.
    we assume NULL consumer is always in default frontend.

    New flow is something like below.
    1)Home Network device type is found using tag present in null consumer
    2)Find the number of home network device using shim capability
    3)Set home_network_xconnection to true if a live xconnection is
      not in pending state and its using default frondend
    4) Set pending_xconnection to true only if a xconnection is in pending
       state and producer is not allocated and if producer is allocated and
       number of default frontends is greater the one.
       (
            a) In case of zapper we have more demux then producer, hence a
            pending xconnection pends on producer ie null consumer if it
            exists
            b) In case of PVR we may have producer and new xconn might be waiting
            for demux, so free null
            c) In case of hybrid box we need to check if we are waiting on a default
            producer, if so free null consumer and give the producer to waiting
            xconnection.
       )
    5) When null consumer is present we set variable null_consumer and front
       end xconnection to true.
    6) Based on variables set in 3,4,5 we take decision to delete or create
       null consumer
*/
    if(OK == XCGetHomeNetworkDeviceData(&home_network_device_type, &home_device_number))
    {
        /* CQ865383: Check if VOD enabled, If yes get the network-id assigned for VOD services */
        if(OK == GetCoreConfigVODNetworkID(&vod_network_id))
        {
            vod_enabled = TRUE;
        }

        for (i = 0; i < MAX_XCONNECTIONS; i++)
        {
            /* Check all the Xconnections and collect the required data */
            /* Destroy NULL consumer if service group xconnection is pending for
               resources, in case of Zapper STB for VOD */
            if (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING ||
                xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD ||
                xc_core_connections[i].conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK || /* CQ1506741 */
                xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE || /* CR2097774 */
                xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE ||
               ((xc_core_connections[i].conn_type == XCONNTYPE_SERVICE_GROUP_DISCOVERY) &&
                (xc_core_connections[i].state == XC_PENDING) &&
                (home_device_number == 1)))
            {
                if (xc_core_connections[i].state > XC_PENDING)
                {
                    xconn_src_network_id = (USHORT)((xc_core_connections[i].src_cfg.type.event.original_network_id[0] <<8 ) |
                                                    (xc_core_connections[i].src_cfg.type.event.original_network_id[1]));

                    is_null_consumer_creation = XCCheckForNullConsumerCreationWithLNBNo(xc_core_connections[i].pprod->prod_device.dev_no);

#ifdef HOME_TS_MON_ENHANCEMENT
                    if ((num_of_ts_id_registered > 0) && (GetHomeTSMonitoringStatus() == TRUE))
#else
                        if (num_of_ts_id_registered > 0)
#endif /* HOME_TS_MON_ENHANCEMENT */
                        {
                            xconn_src_ts_id = (USHORT)((xc_core_connections[i].src_cfg.type.event.transport_stream_id[0] << 8 ) |
                                                       (xc_core_connections[i].src_cfg.type.event.transport_stream_id[1]));
                            for (j = 0; j< num_of_ts_id_registered; j++)
                            {
                                if (( xconn_src_network_id == registered_home_ts[j].original_network_id ) &&
                                    ( xconn_src_ts_id == registered_home_ts[j].transport_stream_id ))
                                {
                                    home_network_xconnection = TRUE;
                                    break;
                                }
                            }
                        }
                        else
                        {
#ifndef HOME_TS_MON_ENHANCEMENT
                            /* When LIVE is available we should kill NULL_CONSUMER_XCONN while Home TS monitoring is OFF.
                              * This has to be done regardless of whether we are on Home network or not. #ifndef is a hack to force it.
                              *
                              * CQ865383: In case of IP Frontend, though xconn-src-network-id doesn't match with home-network-id,
                              * we can treat that as home-network-xconnection provided it is not a VOD xconnection.
                              */

                            tune_home_network = IsHomeNetwork(xconn_src_network_id);

                            if( (tune_home_network == TRUE) ||
                                ( ((PDT_IPFRONTEND == xc_core_connections[i].pprod->selected_fe) || (PDT_MEMORYFRONTEND == xc_core_connections[i].pprod->selected_fe))
                                 )
                              )
#endif /* HOME_TS_MON_ENHANCEMENT */
                            if (vod_enabled ? (xconn_src_network_id != vod_network_id) : TRUE) /*ULive01127017*//* VOD live xconn should never be considered for this */
                            { /* Home Network Service */
                                if(xc_core_connections[i].pprod->selected_fe == home_network_device_type)
                                {
                                    /*    Set home_network_xconnection to true if a live xconnection is
                                          not in pending state and its using default frondend
                                    */
                                    home_network_xconnection = TRUE;
                                }
                            }
                        }

                        if(xc_core_connections[i].pprod->selected_fe == home_network_device_type)
                        {
                            frontend_xconnection = TRUE;
                        }
                    }
                    else if (xc_core_connections[i].state == XC_PENDING)
                    {
                        if(TRUE == XCIsPendingProducerOnDefaultFrontend(&xc_core_connections[i],
                                                                        home_network_device_type,
                                                                        home_device_number))
                        {
                            /*
                                   Set pending_xconnection to true only if a xconnection is in pending
                                   state and producer is not allocated and if producer is allocated and
                                   number of default frontends is greater the one.
                            */
                            pending_xconnection = TRUE;
                        }
                        /* CQ:1255893 */
                        else if ( ( xc_core_connections[i].pprod != NULL ) &&
                                   ( TRUE == XCIsXconnPendingOnNullConsDemux( &xc_core_connections[i],
                                      xc_core_connections[i].pprod->selected_fe,
                                      xc_core_connections[i].pprod->prod_device.dev_no ) ) )
                        {
                            /* If this x-connection is not allocated with producer, then destroying NULL won't
                            make this x-connection go to CONFIGURED state. */
                            pending_xconnection = TRUE;
                        } /* CQ:1255893 */

                        else
                        {   /* This scenarion was not handled at all!
                             * First observed in SCTV IP MS VOD, when tuning to cable after
                             * coming out of IP VOD.
                             * TBD: home_network_xconnection needs to be handled too, if required. */

                            if ( ( xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING ) ||
                                 ( xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE ) || /* CR2097774 */
                                 ( xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE ) ||
                                 ( xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD ) )
                            {
                                frontend_xconnection = TRUE;
                            }
                        }
                    }
                }
                else if((xc_core_connections[i].conn_type == XCONNTYPE_NULL_CONSUMER) &&
                        (xc_core_connections[i].state >= XC_PENDING))
                {
                    null_consumer = TRUE;
                    frontend_xconnection = TRUE;
                    xconnection = xc_core_connections[i].xconnection;
                }
                else if((xc_core_connections[i].conn_type == XCONNTYPE_SERVICE_GROUP_DISCOVERY) &&
                        (xc_core_connections[i].state > XC_PENDING))
                {
                    /* Consider SGD only if it is already established not pending */
                    sgd_xconnection = TRUE;
                }
            }

        /* 1. Null consumer is created only for SI monitoring which is done
         *    on home network. Hence create it only if there is no frontend
         *    on the home network.
         * 2. Also, any pending xconnection is given higher priority over
         *    null consumer. Hence there should be no pending connection. */

        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckLegacyNullConsumer",
                            "home_network_xconnection=%s pending_xconnection=%s",
                            (home_network_xconnection)?"TRUE":"FALSE",
                            (pending_xconnection)?"TRUE":"FLASE"));

        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckLegacyNullConsumer",
                            "XCONN_DBG - at[%u] XCCheckLegacyNullConsumer frontend_xconnection %d null_consumer %d",
                            OSTimeGet(),
                            frontend_xconnection,
                            null_consumer ));

        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckLegacyNullConsumer",
                            "SGD xconnection = %s",
                            (sgd_xconnection)?"TRUE":"FALSE"));

        if ((!home_network_xconnection) && (!pending_xconnection) && (is_null_consumer_creation))
        {
            switch (null_consumer)
            {
                case TRUE:
                {
#ifdef HOME_TS_MON_ENHANCEMENT
                    if ((GetHomeTSMonitoringStatus() == FALSE) ||
                        ((num_of_ts_id_registered > 0) && (GetHomeTSMonitoringStatus() == TRUE) &&
                         (IsNullConsumerOnRegisteredTS() == TRUE)))
#else
                    if ((num_of_ts_id_registered == 0) ||
                        ((num_of_ts_id_registered > 0) &&
                         (IsNullConsumerOnRegisteredTS() == TRUE)))
#endif /* HOME_TS_MON_ENHANCEMENT */
                    {
                        break;
                    }
                    else
                    {
                       /* Null descriptor is not equal to the registered transponder.
                        * Hence it should be deleted and a null consumer should be
                        * created on the registered transponder immediately.
                        * This is to support SI Monitoring on only registered transponder */

                        if (XCGetCoreConnection(xconnection, &pnc) == OK)
                        {
#ifdef VG_SESSION_SUPPORT
                            VGSS_CloseVGSession(pnc);
#endif /* VG_SESSION_SUPPORT */
                            (void)XCSendEventsOnDestruction(xconnection);
                            (void)XCStopXconnection(pnc,pnc->state);
                            (void)XCDestroyXConnection(pnc);
                        }
                    }
                }
                break;

                case FALSE:
                {
                    /* 1. Device_no > 1 indicates there are more than one frontend
                     *    and hence we create a null consumer irrespective of value
                     *    of the flag frontend_xconnection.
                     * 2. Device number = 1 indicates Zapper box (only one tuner).
                     *    Hence in that case we create null consumer only if there
                     *    are no xconnections with frontend connected. */

                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckLegacyNullConsumer","home_device_number=%d frontend_xconnection=%d",
                                                                        home_device_number, frontend_xconnection));
                    if((home_device_number > 1) ||
                       ((home_device_number == 1) && (frontend_xconnection == FALSE)))
                    {
                        if (XCRequestConfigureXConnection(XCONNTYPE_NULL_CONSUMER,
                                                          (XCONNID) NULL_XCONN_ID,
                                                          &xc_null_src_xlocator,
                                                          &xc_null_dest_xlocator,
                                                          &xconnection,
                                                          XCONNECTION_INVALID) == OK)
                        {
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckLegacyNullConsumer", ("Config NULL 1")));

                            status = XCCreateNullConsumer(xconnection);

                            /*
                             * 1. The function XCCreateNullConsumer used to return OK and NOT_OK
                             *    only till now. Now, it will return other status like
                             *    HARDWARE_RESTRICTION or PARAMETER_ERROR which is returned by
                             *    HDI or SHIM.
                             * 2. For HARDWARE_RESTRICTION & PARAMETER_ERROR, though
                             *    the actual tuning hasnt happened, the resources are configured
                             *    and hence this xconnection should not be destroyed.
                             * 3. It can inturn be re-used to tune by giving other params.
                             * 4. Hence the conditions are checked before deleting the
                             *    NULL_CONSUMER xconnection.
                             * 5. If the status is anyhting other than the above 3, it means no
                             *    resources are available and hence the null consumer xconnection
                             *    must be destroyed and NOT_OK status is returned to the caller.
                             */

                            if ( status != OK )
                            {
                                if( ( status != HARDWARE_RESTRICTION ) &&
                                    ( status != PARAMETER_ERROR ) )
                                {
                                    if (XCGetCoreConnection(xconnection, &pnc) == OK)
                                    {
#ifdef VG_SESSION_SUPPORT
                                        VGSS_CloseVGSession(pnc);
#endif /* VG_SESSION_SUPPORT */
                                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCheckLegacyNullConsumer", "Free 1 (null)"));
                                        (void)XCStopXconnection(pnc,pnc->state);
                                        (void)XCDestroyXConnection(pnc);
                                        xconnection = XCONNECTION_INVALID;
                                        status = NOT_OK;
                                    }
                                }
                            }
                        }
                    }
                }
                break;

                default:
                    break;
            }
        }

        if ((pending_xconnection == TRUE) || (home_network_xconnection == TRUE))
        { /* delete null consumer when home network xconn or pending xconn is there */
            if(null_consumer == TRUE)
            {
                if (XCGetCoreConnection(xconnection, &pnc) == OK)
                {
#ifdef VG_SESSION_SUPPORT
                    VGSS_CloseVGSession(pnc);
#endif /* VG_SESSION_SUPPORT */
                    xconn_type = pnc->conn_type;
                    (void)XCSendEventsOnDestruction(xconnection);
                    (void)XCStopXconnection(pnc,pnc->state);
                    (void)XCDestroyXConnection(pnc);
#ifdef ENABLE_MHC_SUPPORT
                    MHC_CONN_Notify_ServiceChange(xconnection,NOT_OK, xconn_type);
#endif
                    xconnection = XCONNECTION_INVALID;
                }
            }
            /* check whether to destroy  sgd_xconnection if there is a pending live or record xconn and SGD is already established */
            else if((pending_xconnection == TRUE) && (sgd_xconnection == TRUE))
            {
                XCCheckServiceGrpDiscovery();
            }
        }

        *reference_xconnection = xconnection;
    }

    return(status);
}
#endif

/*******************************************************************************
 *
 *  Function Name : XCIsXconnPendingOnNullConsFrontend
 *  Description   :
 *
 *  Parameters    :
 *        CORE_CONNECTION *: core_conn that wants to be checked
 *        PRODUCER_DEV_TYPE: type of producer
 *        DEVICE_NO: no of default frontends available
 *        null_present: If there's NULL consumer x-connection presents
 *        null_frontend_number: Which frontend NULL x-conn is using.
 *  Changes       : none.
 *  Returns       : TRUE if current xconnection is pending on default frontend
 *                : else returns FALSE
 *
 ******************************************************************************/
#ifdef COMMON_XCONNECTION_ENHANCEMENT
static BOOLEAN XCIsXconnPendingOnNullConsFrontend(CORE_CONNECTION *core_conn,
                                             PRODUCER_DEV_TYPE home_network_device_type,
                                             BOOLEAN null_present, UBYTE null_frontend_number )
{
    BOOLEAN is_null_destruction_helpful = FALSE;
    DEVICE_NO cons_dev_no = INVALID_DEVICE;
    CONSUMER_DEV_TYPE cons_dev_type;

    if ( ( core_conn->state != XC_PENDING ) || // 0.1
             ( core_conn->pprod != NULL ) ||  // 0.2
             ( null_present == FALSE ) || // 0.3
             ( null_frontend_number == 255 ) ) // 0.4
    {
        is_null_destruction_helpful = FALSE; // Not pending on home type frontends.
    }
    else
    {
        XCGetConsumerAvailability(core_conn, &cons_dev_no, &cons_dev_type);

        /* Check Null Cons has to be freed to get a free producer */
        is_null_destruction_helpful = RESCheckNullConsToBeDestroyedForProd(
                                                        home_network_device_type,
                                                        cons_dev_type,
                                                        null_present,
                                                        null_frontend_number
                                                        );

    }
    return is_null_destruction_helpful;

}

#else
#endif

#if !defined(COMMON_XCONNECTION_ENHANCEMENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : XCIsPendingProducerOnDefaultFrontend
 *  Description   : This function is only used by OBSOLETE designs
 *
 *  Parameters    :
 *                  CORE_CONNECTION *: core_conn that wants to be checked
 *                  PRODUCER_DEV_TYPE: type of producer
 *                  DEVICE_NO: no of default frontends available
 *  Changes       : none.
 *  Returns       : TRUE if current xconnection is pending on default frontend
 *                : else returns FALSE
 *
 ******************************************************************************/
static BOOLEAN XCIsPendingProducerOnDefaultFrontend(CORE_CONNECTION * coreCon,
                                             PRODUCER_DEV_TYPE home_network_device_type,
                                             DEVICE_NO home_device_number)
{
    BOOLEAN ret_value = FALSE;

    if(home_device_number > 1)
    {
        /*PVR box with two tuner just return true*/
        ret_value = TRUE;
    }
    else if(1 == home_device_number)
    {
        /*Zapper case*/
        /*If producer is allocated and we are waiting on producer*/
        /*The required resource type is already allocated to someone, ie null consumer*/
        if((XCGetProducerAvailability(&coreCon->src_cfg, 0, home_network_device_type) != RES_UNALLOCATED)
          && (coreCon->pprod == NULL))
        {
            ret_value = TRUE;
        }
    }

    return ret_value;
}


/*******************************************************************************
 *
 *  Function Name : XCIsXconnPendingOnNullConsDemux
 *  Description   : Check if xconnection is pending on demux
 *
 *  Parameters    :
 *                  CORE_CONNECTION *: core_conn that wants to be checked
 *                  PRODUCER_DEV_TYPE: type of producer
 *                  DEVICE_NO: no of default frontends available
 *  Changes       : none.
 *  Returns       : TRUE if current xconnection is pending on demux
 *                : else returns FALSE
 *
 ******************************************************************************/

static BOOLEAN XCIsXconnPendingOnNullConsDemux(CORE_CONNECTION *pcc,
                                             PRODUCER_DEV_TYPE frontend_device_type,
                                             DEVICE_NO frontend_device_number)
{
    /* This function will check
     * 1. There're available demux(es)
     * 2. This demux is capable to be connected to frontend
     * 3. This demux is occupied by NULL x-connection
     */
    UBYTE conn = 0;
    CORE_CONNECTION *null_xconn = NULL;
    DEVICE_NO cons_dev_no = INVALID_DEVICE;
    CONSUMER_DEV_TYPE cons_dev_type;
    BOOLEAN ret_value = FALSE;

    if ( pcc == NULL )
    {
        /* Will rarely happens */
        ret_value = FALSE;
    }
    else
    {
        XCGetConsumerAvailability(pcc, &cons_dev_no, &cons_dev_type);

        /* Find NULL consumer x-connection */
        for ( conn = 0; conn < MAX_XCONNECTIONS; conn++ )
        {
            if ( xc_core_connections[conn].conn_type == XCONNTYPE_NULL_CONSUMER )
            {
                null_xconn = &xc_core_connections[conn];
            }
        }

        if ( ( null_xconn != NULL )
            && ( null_xconn->pdemux != NULL ) )
        {
            /* Check Null Cons has to be freed to get a free Demux */
            ret_value = RESCheckNullConsToBeDestroyedForDemux(
                                                        frontend_device_type,
                                                        cons_dev_type,
                                                        null_xconn->pdemux->demux_device.dev_no,
                                                        frontend_device_number
                                                        );
        }

     }
    return (ret_value);
}

#endif /* COMMON_XCONNECTION_ENHANCEMENT */

/*******************************************************************************
 *
 *  Function Name : XCAddPendingProducer
 *  Description   : Increase the pending connection counter on given producer type.
 *
 *  Parameters    :
 *        XLOCATOR*: pointer to XLOCATOR structure with producer info and producer devide type.
 *  Changes       : none.
 *  Returns       : void.
 *
 ******************************************************************************/
static void XCAddPendingProducer(const XLOCATOR *src_cfg, PRODUCER_DEV_TYPE device_type)
{

    switch(src_cfg->type.event.tag & 0xF0)
    {
        case XLOCATOR_TYPE_EVENT_DVB_SI:
            if (device_type == PDT_SATFRONTEND)
            {
                xc_pending_on_sat_frontend++;
            }
            else if (device_type == PDT_CABLEFRONTEND)
            {
                xc_pending_on_cable_frontend++;
            }
            else if (device_type == PDT_DTTVFRONTEND)
            {
                xc_pending_on_dtt_frontend++;
            }
            /* GET - IP  CQ1134276 */
            else if (device_type == PDT_IPFRONTEND)
            {
                xc_pending_on_ip_frontend++;
            }
            else if (device_type == PDT_MEMORYFRONTEND)
            {
                xc_pending_on_nwf_frontend++;
            }
            break;

        /* ULive01170731-OTT VOD development in CORE */
        case XLOCATOR_TYPE_IP:
            if(device_type == PDT_MEMORYFRONTEND)
            {
                xc_pending_on_nwf_frontend++;
            }
            break;

        case XLOCATOR_TYPE_FILE:
            xc_pending_on_play_file++;
            break;

        default:
            break;
    }

    /* Note: this must be changed in the future if we add other kind
    of front-ends */
}


/*******************************************************************************
 *
 *  Function Name : XCAddPendingConsumer
 *  Description   : Increase the pending connection counter over notified
 *        consumers.
 *
 *  Parameters    :
 *        XLOCATOR*: pointer to XLOCATOR structure with consumer info.
 *  Changes       : none.
 *  Returns       : void.
 *
 ******************************************************************************/
static void XCAddPendingConsumer(const XLOCATOR *dest_cfg)
{
    switch (dest_cfg->type.file.tag & 0xF0)
    {
        case XLOCATOR_TYPE_FILE:
            xc_pending_on_record_file++;
            break;
        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
        case XLOCATOR_TYPE_CONTEXT:
            xc_pending_on_context[dest_cfg->type.context.context_id]++;
            break;

        default:
            break;
    }

}


/*******************************************************************************
 *
 *  Function Name : XCSubPendingProducer
 *  Description   : Decrease the pending connection counter on given type of producer.
 *
 *  Parameters    :
 *        XLOCATOR*: pointer to XLOCATOR structure with producer info and producer device type.
 *  Changes       : none.
 *  Returns       : void.
 *
 ******************************************************************************/
static void XCSubPendingProducer(const XLOCATOR *src_cfg, PRODUCER_DEV_TYPE device_type)
{

    switch(src_cfg->type.event.tag & 0xF0)
    {
        case XLOCATOR_TYPE_EVENT_DVB_SI:
            /* GET - IP  CQ1134276 */
            switch(device_type)
            {
                case PDT_SATFRONTEND:
                    xc_pending_on_sat_frontend--;
                break;

                case PDT_CABLEFRONTEND:
                    xc_pending_on_cable_frontend--;
                break;

                case PDT_DTTVFRONTEND:
                    xc_pending_on_dtt_frontend--;
                break;

                case PDT_IPFRONTEND:
                    xc_pending_on_ip_frontend--;
                break;

                case PDT_MEMORYFRONTEND:
                    xc_pending_on_nwf_frontend--;
                break;

                default:
                break;
            }
        break;

        /* ULive01170731-OTT VOD development in CORE */
        case XLOCATOR_TYPE_IP:
            switch(device_type)
            {
                case PDT_MEMORYFRONTEND:
                    xc_pending_on_nwf_frontend--;
                break;

                default:
                break;
            }
        break;


        case XLOCATOR_TYPE_FILE:
            xc_pending_on_play_file--;
            break;

        default:
            break;
    }

    /* Note: this must be changed in the future if we add other kind
    of front-ends */
}


/*******************************************************************************
 *
 *  Function Name : XCSubPendingConsumer
 *  Description   : Decrease the pending connection counter over notified
 *        consumers.
 *
 *  Parameters    :
 *        XLOCATOR*: pointer to XLOCATOR structure with consumer info.
 *  Changes       : none.
 *  Returns       : void.
 *
 ******************************************************************************/
static void XCSubPendingConsumer(const XLOCATOR *dest_cfg)
{
    switch (dest_cfg->type.file.tag & 0xF0)
    {
        case XLOCATOR_TYPE_FILE:
            xc_pending_on_record_file--;
            break;
        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
        case XLOCATOR_TYPE_CONTEXT:
            xc_pending_on_context[dest_cfg->type.context.context_id]--;
            break;

        default:
            break;
    }

}


/*******************************************************************************
 *
 *  Function Name : XCClearXConnectionTimer
 *  Description   : Look in the timers array if there is any timer asociated
 *        with the given xconnection and clear them in that case.
 *
 *  Parameters    :  xconnection just destroyed.
 *  Changes       : timers array.
 *  Returns       : None.
 *
 ******************************************************************************/
void XCClearXConnectionTimer(XCONNECTION xconnection)
{
    UBYTE  slot;

    /* if there was a timer assosiated with xconnection - clear it here */
    for (slot = 0; slot < MAX_TIMERS_SVM; slot++)
    {
        /* find a timer in svm_timers_array if there is one*/
        if ((svm_timers_array[slot].in_use) &&
            (svm_timers_array[slot].xconnection == xconnection))
        {
            (void)TimerClearTimerEx(SVM_TASK, svm_timers_array[slot].timer_id);
            svm_timers_array[slot].in_use = FALSE;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : UpdateEitscOthersTsRef
 *  Description   : For some project EITSC Others is broadcasted only in Home TS.
 *          This function updates eitsc_others_transport_id & eitsc_others_network_id from the NIT delivery descriptor
 *
 *  Parameters    : empty .
 *  Changes       : several fields in XC_FRONTEND_PRODUCER
 *  Returns       : void
 *
 ******************************************************************************/
#ifdef HOME_TS_FROM_DEFAULT_ENTRY_POINT
static void UpdateDefaultHomeTsRef(void)
{
    USHORT default_entry_point_index;
    DELIVERY_DESC delivery_desc = {0};
    UBYTE coreTag;
    STATUS ret;
    SERVICE_REF serv_ref;
    BOOLEAN match_found = FALSE;

    default_home_transport_id = INVALID_TS_ID;
    default_home_network_id  = INVALID_NETWORK_ID;

    default_entry_point_index = CLIENT_DefaultStartupEntryPointIndex();
    delivery_desc.tag = CLIENT_EntryPointType ();

    ret = CLIENT_getDefaultTuningData(default_entry_point_index, &delivery_desc);

    if(ret == OK)
    {
        coreTag = ConvertApiDelTagToCoreTag(delivery_desc.tag);
        delivery_desc.tag = coreTag;
        match_found  = MatchDeliveryDescriptor(&delivery_desc,&serv_ref);
        if(match_found == TRUE)
        {
            default_home_transport_id = serv_ref.transport_stream_id;
            default_home_network_id  = serv_ref.original_network_id;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateDefaultHomeTsRef", "Updated Default Home Ts idd: %d, Default Home network id: %d from NIT",default_home_transport_id,default_home_network_id ));
         }
         else
         {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UpdateDefaultHomeTsRef", "Home Ts is not Found in NIT ACTUAL"));
         }
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : ActionNewNit
 *  Description   : Action executed when the event SVM_EV_NEW_NIT is received
 *        from DBM. The NIT is being acquired only in one xconnection because
 *        it is suppose to be a global SI table. For this reason, this function
 *        has to update all the xconnection with a front-end involved.
 *
 *  Parameters    : empty payload.
 *  Changes       : several fields in XC_FRONTEND_PRODUCER
 *  Returns       : OK.
 *
 ******************************************************************************/
STATUS ActionNewNit(void *payload)
{
    ULONG i;
    SVM_PL_NEW_NIT *svm_payload = (SVM_PL_NEW_NIT *)payload;
    BOOLEAN match_found = FALSE;
    SERVICE_REF serv_ref;

    if(svm_payload != NULL)
    {
        if(svm_payload->update_null_ids == TRUE)
        {
            if(StepScan_IsSearching() == (BOOLEAN)FALSE)
            {
                if((null_ts_id == 0)||(null_network_id == 0))
                {
                    match_found  = MatchDeliveryDescriptor(&null_consumer_descriptor,&serv_ref);
                    if(match_found == TRUE)
                    {
                        null_ts_id = serv_ref.transport_stream_id;
                        null_network_id = serv_ref.original_network_id;
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewNit", "Updated null ts id: %d, null network id: %d from NIT",null_ts_id,null_network_id));
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"ActionNewNit", "Null Consumer delivery is not Found in NIT ACTUAL"));
                    }
                }
            }
        }

        if(svm_payload->valid_nit_signature == TRUE)
        {
            for (i = 0; i < MAX_XCONNECTIONS; i++)
            {
                if ((xc_core_connections[i].state > XC_PENDING) &&
                    ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING) ||
                     (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) || /* CR2097774 */
                     (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE) ||
                     (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD) ||
                     (xc_core_connections[i].conn_type == XCONNTYPE_NULL_CONSUMER)))
                {
                    NewNitReceived(&xc_core_connections[i]);
                }
            }
        }
    }
#ifdef ENABLE_MEDIA_GATEWAY
    SendSystemStatusInfoUpdate(HNSM_SI_NIT_TABLE_ID_MASK | HNSM_SI_BAT_TABLE_ID_MASK);
#endif

#ifdef HOME_TS_FROM_DEFAULT_ENTRY_POINT
    UpdateDefaultHomeTsRef();
#endif

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : XCGetPmtContext
 *  Description   : Get pointers to Lock and Unlock functions to be used to
 *                  access to the PMT in the xconnection given.
 *
 *  Parameters    : XCONNECTION xconnection, XC_PMT_TABLE_ACCESS *pmt_context (OUT)
 *  Changes       : pmt_context.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS XCGetPmtContext(XCONNECTION xconnection, XC_PMT_TABLE_ACCESS *pmt_context)
{
    CORE_CONNECTION *pcc;
    PRODUCER_CLASS *prod_class;
    STATUS status = NOT_OK;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)    /* xconnection exists */
    {
        if(pcc->state > XC_PENDING)
        {
            status = RESGetProducerClass(pcc->pprod->prod_device.dev_type, pcc->pprod->prod_device.dev_sub_type, &prod_class);
            if(OK == status)
            {
                pmt_context->Lock = prod_class->lock_pmt;
                pmt_context->Unlock = prod_class->unlock_pmt;
            }

            status = OK;
        }
    }

    return(status);
}



/*******************************************************************************
 *
 *  Function Name : XCGetLiveServiceAndStatus
 *  Description   : Get service_reference and status of the service running
 *                  in a live-viewing xconnection, if this exists.
 *
 *  Parameters    : SERVICE_REF *service (OUT), SERVICE_STATUS *status (OUT)
 *  Changes       : given parameters.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS XCGetLiveServiceAndStatus(SERVICE_REF *service, SERVICE_STATUS *status)
{
    STATUS out_status = NOT_OK;
    SHORT i;

    XCGetLock();    /* Called by other tasks - we need to lock */

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state > XC_PENDING) &&
            (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING))
        {
            XCGetCurrentServiceRef(xc_core_connections[i].xconnection, service);
            if (XCGetCurrentServiceStatus(xc_core_connections[i].xconnection, status) == OK)
            {
                out_status = OK;
            }
        }
    }

    XCFreeLock();

    return(out_status);
}

/*******************************************************************************
 *
 *  Function Name : XCCreateNullConsumer
 *  Description   : Creates NULL_CONSUMER - xconnection involving the front_end and undefined consumer
 *
 *
 *  Parameters    : OUT: xconnection
 *
 *  Changes       :
 *  Returns       :STATUS
 *
 ******************************************************************************/
STATUS XCCreateNullConsumer(XCONNECTION xconnection)
{
    PRODUCER_CLASS *prod_class;
    CONSUMER_CLASS *cons_class;
    CORE_CONNECTION * pnc;
    STATUS status = NOT_OK;
    UBYTE producer_xconn_index = 0;
#ifdef ENABLE_MHC_SUPPORT
    NOTIFICATION_HANDLER_LIST mhcHandlerLlist = {CLIENT_MHC,{0}};
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
    NOTIFICATION_HANDLER_LIST resmonHandlerList = {CLIENT_SVM_XCON_RESMON,{0}};
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
    NOTIFICATION_CLIENT_LIST  clientHandlerLlist = {0};
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCreateNullConsumer","XCONN_LEVEL1_DBG - at[%u] XCCreateNullConsumer xconn %d", OSTimeGet(), xconnection ));
    /* There have to be available slots. Must return ok */
    if (XCGetCoreConnection(xconnection, &pnc) == OK)
    {
#ifdef ENABLE_MHC_SUPPORT
        mhcHandlerLlist.tag = CLIENT_MHC;
        mhcHandlerLlist.xconn_notify_handler = Client_MHC;
        clientHandlerLlist.num_clients = MHC_CLIENT;
        clientHandlerLlist.hndlr_list[0] = mhcHandlerLlist;

        /* Add XCON Resource Monitor observer */
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        resmonHandlerList.tag = CLIENT_SVM_XCON_RESMON;
        resmonHandlerList.xconn_notify_handler = Client_SVM_XCON_RESMON;
        clientHandlerLlist.hndlr_list[clientHandlerLlist.num_clients] = resmonHandlerList;
        clientHandlerLlist.num_clients++;
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        pnc->notify_client = (UBYTE)TRUE;
        pnc->client_list = clientHandlerLlist;
#endif
        /* There have to be available resoures. Must return ok */
        status = XCEstablishXConnection(pnc);
        if ( ( status == OK ) ||
             ( status == PARAMETER_ERROR ) ||
             (status == HARDWARE_RESTRICTION ) )
        {
            /*Initalize the request handle value*/
            pnc->xconn_handle = XCONNECTION_HANDLE_ILLEGAL;

            /* Send event to DBM */
            XCSendEventsOnCreation(pnc);

            /* Change xconnection to running */
            /* We have to simulate the PMT arrival. It doesn't affect because a
            null-consumer doesn't have to program PIDs of elementary streams, it
            is used just for PSI-SI tables */
            if(OK == RESGetConsumerClass(pnc->pcons->cons_device.dev_type, &cons_class))
            {
                cons_class->cons_notify_new_pmt(pnc->pcons);
            }

            /* Get index of this xconn */
            if (XCGetSharedProducerIndex (pnc, &producer_xconn_index) == OK)
            {
                if(OK == RESGetProducerClass(pnc->pprod->prod_device.dev_type, pnc->pprod->prod_device.dev_sub_type, &prod_class))
                {
                    prod_class->xconn_run(pnc->pprod, producer_xconn_index); /* Start producer */
                }
            }

            if(OK == RESGetConsumerClass(pnc->pcons->cons_device.dev_type, &cons_class))
            {
                cons_class->xconn_run(pnc->pcons);
            }
           CLEAR_SERVICE_STATUS_MASK_BIT(pnc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCreateNullConsumer","status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionTuningMonitoring
 *  Description   :    Called when xconn for tuning monitoring is configured
 *                     will configure and allocate resources for it same as for null consumer
 *
 *
 *  Parameters    : ptr to the payload
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS ActionTuningMonitoring(void *payload)
{
    STATUS status                             = NOT_OK;
    DEVICE_NO  tuner_no                       = 0;
    XCONNECTION xconnection                   = XCONNECTION_INVALID;
    PRODUCER_DEV_TYPE prod_type               = PDT_UNSPECIFIED;
    SVM_PL_TUNING_MONITORING* tun_mon_payload = NULL;
    SVM_TUNING_MONITORING_INFO tuning_mon_info = {TUNING_MONITORING_PARAM_TYPE_NONE};
    XLOCATOR  src_locator                     = {{{0}}};

    if (NULL != payload)
    {
       tun_mon_payload  = (SVM_PL_TUNING_MONITORING*)payload;
       tuning_mon_info  =  tun_mon_payload->mon_info;
       tuner_no  = tuning_mon_info.tuner_info.tuner_no;
       prod_type = ConvertAPIFETypeToCoreFEType (tuning_mon_info.tuner_info.tuner_type);
       XCGetLock();
       /* Check whether specified front end is used */
       if(OK == XCCheckFrontEndUsed(prod_type, tuner_no, &xconnection))
       {
           status = OK;
#ifdef ENABLE_USB_FRONTEND_SUPPORT
           /*  Tuner is used in home delivery, check if it is connected.
               It may be disconnected for USB tuner */
           if (XCCheckTunerConnectivityForXconn(xconnection)  != OK)
           {
               status = NOT_OK;
           }
#endif
           (void)XCFreeLock();
        }
        else
        {
            (void)XCFreeLock();
#ifdef CDI
           /* FrontEnd not in use, Need to create Tuning Monitoring X-Connection */
            if (tuning_mon_info.tuning_mon_param_type == TUNING_MONITORING_PARAM_TYPE_TS_REFERENCE)
            {
                src_locator.type.event.tag = XLOCATOR_TYPE_EVENT_DVB_SI;

                src_locator.type.event.event_id[0]  = 0;
                src_locator.type.event.event_id[1]  = 0;

                /* Service ID */
                src_locator.type.event.service_id[0]          =
                    (tuning_mon_info.tuning_mon_params.service_ref.service_id >> 8) & 0XFF;
                src_locator.type.event.service_id[1]          =
                    (tuning_mon_info.tuning_mon_params.service_ref.service_id)      & 0XFF;

                /* TS ID */
                src_locator.type.event.transport_stream_id[0] =
                    (tuning_mon_info.tuning_mon_params.service_ref.transport_stream_id >> 8) & 0XFF;
                src_locator.type.event.transport_stream_id[1] =
                    (tuning_mon_info.tuning_mon_params.service_ref.transport_stream_id)      & 0XFF;

                /* Network ID */
                src_locator.type.event.original_network_id[0]  =
                    (tuning_mon_info.tuning_mon_params.service_ref.original_network_id >> 8) & 0XFF;

                src_locator.type.event.original_network_id[1]  =
                    (tuning_mon_info.tuning_mon_params.service_ref.original_network_id)      & 0XFF;

            }
            else if (tuning_mon_info.tuning_mon_param_type == TUNING_MONITORING_PARAM_TYPE_DELIVERY_DESC)
            {
                   /* Will be handled later */
            }
            else
#endif
            {
                /* For backward compatiblity */
                src_locator = xc_null_src_xlocator;
            }
            if (XCRequestConfigureXConnection(XCONNTYPE_TUNING_MONITORING, (XCONNID) NULL_XCONN_ID,
                                              &src_locator, &xc_null_dest_xlocator, &xconnection,
                                              XCONNECTION_INVALID) == OK )
            {
                status = AllocateResForTuningMonitoring(xconnection, tuner_no, prod_type);
            }
        }
    }
   return (status);
}

/*******************************************************************************
 *
 *  Function Name : ActionEndTuningMonitoring
 *  Description   : Called when xconn configured for tuning monitoring needs to be destroyed
 *
 *
 *
 *  Parameters    : ptr to the payload
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS ActionEndTuningMonitoring(void *payload)
{
    XCONNECTION xconnection;
    STATUS status;

    /* Extract xconnection from payload */
    xconnection = ((SVM_PL_END_TUNING_MONITORING*)payload)->xconnection;

    status = XCEndTuningMonitoringXconn(xconnection);

    return status;
}
#ifdef ENABLE_USB_FRONTEND_SUPPORT  /*CQ 01121241*/
/*******************************************************************************
 *
 *  Function Name :  XCCheckTunerConnectivityForXconn
 *  Description   :  Checks whether the tuner for the xconnection is connected or not. An internal
 *                        tuner will always be connected. External tuners (eg. USB tuners) may be
 *                        connected or disconnected
 *
 *  Parameters    : XCONNECTION xconnection : xconn for which tuner connectivity is required
 *
 *  Changes       : -
 *  Returns       : status OK if conencted else NOT_OK
 *
 ******************************************************************************/
STATUS XCCheckTunerConnectivityForXconn(XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if (pcc->pprod != NULL)
        {
            if((((XC_FRONTEND_PRODUCER *)(pcc->pprod))->prod_dev_state == PROD_DEV_INT)
            ||(((XC_FRONTEND_PRODUCER *)(pcc->pprod))->prod_dev_state == PROD_DEV_EXT_CONNECTED))
            {
                status = OK;
            }
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCCheckTunerExists
 *  Description   : The function returns whether a tuner exists for a given frontend type.
 *                        There should be atleast 1 internal or connected external tuner.
 *
 *  Parameters    :  PRODUCER_DEV_TYPE desc_type : frontend type
 *
 *  Changes       : -
 *  Returns       : OK if there is tuner for the frontend type, NOT_OK otherwise.
 *
 ******************************************************************************/
STATUS XCCheckTunerExists(PRODUCER_DEV_TYPE desc_type)
{
    STATUS status = NOT_OK;

    switch (desc_type)
    {
        case PDT_SATFRONTEND:
            /*If there are no satellite tuners existing- (internal or external)
              return NOT_OK*/
              if ( XCGetNumberOfConnectedSatFrontends() > 0)
              {
                status = OK;
              }
        break;

        case PDT_CABLEFRONTEND:
            /*If there are no cable tuners existing- (internal or external)
              return NOT_OK*/
              if ( XCGetNumberOfConnectedCableFrontends() > 0)
              {
                status = OK;
              }
        break;

        case PDT_DTTVFRONTEND:
            /*If there are no dtt tuners existing- (internal or external)
              return NOT_OK*/
              if ( XCGetNumberOfConnectedDTTFrontends() > 0)
              {
                status = OK;
              }
        break;

        case PDT_IPFRONTEND:
              if ( XCGetNumberOfIPFrontends() > 0)
              {
                status = OK;
              }
        break;

        case PDT_MEMORYFRONTEND:
              if ( XCGetNumberOfNwfFrontends() > 0)
              {
                status = OK;
              }
        break;

        case PDT_FILE:
            /* This is to take care of RB_PLAYBACK */
                status = OK;
        break;

        default:
        break;
    }

    return status;
}
#endif /*ENABLE_USB_FRONTEND_SUPPORT    */

/*******************************************************************************
 *
 *  Function Name : XCCheckTunerIDConnected
 *  Description   : The function returns OK if the given tuner id is an internal or in connected
 *                       state in case of external tuner. It returns NOT_OK otherwise
 *
 *  Parameters    :  PRODUCER_DEV_TYPE desc_type : frontend type
 *
 *  Changes       : -
 *  Returns       : OK if there is tuner for the frontend type, NOT_OK otherwise.
 *
 ******************************************************************************/
STATUS  XCCheckTunerIDConnected(DEVICE_NO tuner_id, PRODUCER_DEV_TYPE desc_type)
{
    STATUS status = NOT_OK;
    PROD_DEVICE_STATE prod_dev_state;

    status = RESGetProducerDeviceState(tuner_id, desc_type, &prod_dev_state);
    if(OK == status)
    {
        if( (prod_dev_state == PROD_DEV_EXT_CONNECTED) ||
        (prod_dev_state == PROD_DEV_INT))
        {
            status = OK;
        }
    }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : XCCheckTunerUsed
 *  Description   : Checks that the given tuner is used  in  the live-view/record/null_cons xconnection
 *                    If yes, relevant xconnection is returned
 *                  If not, status of NOT_OK is returned
 *                    (XCONNID_TUNING_MONITORING)
 *
 *  Parameters    : IN: tuner number;  OUT: ptr to xconnection
 *
 *  Changes       :
 *  Returns       : xconnection
 *
 ******************************************************************************/
STATUS XCCheckTunerUsed(DEVICE_NO tuner_no, XCONNECTION *xconnection)
{
    UBYTE i;
    STATUS status = NOT_OK;

    for(i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state > XC_PENDING) &&
            ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||/* CR2097774 */
             (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_NULL_CONSUMER)||
             (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD))
              &&
             (xc_core_connections[i].pprod->prod_device.dev_no == tuner_no))
        {
            /* given tuner is involved in the live-view xconnection or
               in the "running" "null" connection  */

            *xconnection = xc_core_connections[i].xconnection;
            status = OK;
            break;
        }

    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : XCCheckFrontEndUsed
 *  Description   : Checks that the given tuner is used  in  the
 *                  live-view/record/null_cons/tuning monitoring xconnection
 *                    If yes, relevant xconnection is returned
 *                  If not, status of NOT_OK is returned
 *
 *
 *  Parameters    : IN: tuner number, tuner type;  OUT: ptr to xconnection
 *
 *  Changes       :
 *  Returns       : OK if we find a xconnection with combination of tuner_no and prod_type
 *
 ******************************************************************************/
STATUS XCCheckFrontEndUsed(PRODUCER_DEV_TYPE  prod_type,DEVICE_NO tuner_no, XCONNECTION *xconnection)
{
    UBYTE i;
    STATUS status = NOT_OK;

    for(i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state > XC_PENDING) &&
            ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) || /* CR2097774 */
             (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_NULL_CONSUMER)||
             (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_TUNING_MONITORING)
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD to xconn types to check front ends used */
            || (xc_core_connections[i].conn_type == XCONNTYPE_LDAI_SCD )) &&
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
             /* ULive01130466  - Here it should consider TUNING MONITORING also */
             (xc_core_connections[i].pprod->prod_device.dev_no == tuner_no) &&
              ( prod_type == xc_core_connections[i].pprod->selected_fe))
        {
            /* given tuner is involved in the live-view xconnection or
               in the "running" "null" connection or tuning monitoring xconn */
            *xconnection = xc_core_connections[i].xconnection;
            status = OK;
            break;
        }

    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCGetFrontendXconnList
 *  Description   :  The function returns the list of active xconnections that are using the tuner of
 *                         the given frontend type.
 *
 *
 *  Parameters    : IN : PRODUCER_DEV_TYPE prod_type : frontend type of the tuner
 *                         IN :DEVICE_NO tuner_no : tuner number
 *                         INOUT :UBYTE *num_xconn : total number of xcons on the tuner
 *                         INOUT :XCONNECTION *xconn_list : list of xcons on the tuner
 *
 *  Changes       : *num_xconn , *xconn_list
 *  Returns       : status OK if there is atleast 1 xconn
 *
 ******************************************************************************/
STATUS XCGetFrontendXconnList(PRODUCER_DEV_TYPE prod_type,DEVICE_NO tuner_no, UBYTE *num_xconn, XCONNECTION *xconn_list)
{
    UBYTE i;
    STATUS status = NOT_OK;
    CORE_DEVICE_TYPE core_dev_type;
    ULONG sub_dev_type;

    *num_xconn = 0;
    status = RESGetDeviceTypeAndSubType(prod_type, &core_dev_type, &sub_dev_type);
    if(status == OK)
    {
        for(i = 0; i < MAX_XCONNECTIONS; i++)
        {

            if (xc_core_connections[i].pprod != NULL)
            {
                if ((xc_core_connections[i].state >= XC_PENDING) &&
                    ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING) ||
                     (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) || /* CR2097774 */
                     (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE) || /* CR2097774 */
                     (xc_core_connections[i].conn_type == XCONNTYPE_NULL_CONSUMER)||
                     (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD) ||
                     (xc_core_connections[i].conn_type == XCONNTYPE_TUNING_MONITORING)) &&
                     (xc_core_connections[i].pprod->prod_device.dev_no == tuner_no) &&
                     (xc_core_connections[i].pprod->prod_device.dev_sub_type & sub_dev_type ))

                {
                    xconn_list[*num_xconn] = xc_core_connections[i].xconnection;
                    (*num_xconn)++;
                    status = OK;
                }
            }

        }
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCEndTuningMonitoringXconn
 *  Description   : Checks that xconnection for the tuning monitoring purposes was created
 *                    If yes, relevant xconnection is destroyed
 *                  If not -  error is returned - this function must be called only after such a
 *                  xconn was created
 *  Parameters    : IN: xconnection
 *
 *  Changes       :
 *  Returns       : xconnection
 *
 ******************************************************************************/
STATUS XCEndTuningMonitoringXconn(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc = NULL;
    STATUS status=NOT_OK;

    status = XCGetCoreConnection(xconnection, &pcc);

    if(OK == status)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCEndTuningMonitoringXconn",
                                        "conn_type[%d] lock_status[%d]", pcc->conn_type, pcc->service_state.status));
        /* We only need to destroy this xconnection if it was created
        specifically for tuner monitoring */
        if (pcc->conn_type == XCONNTYPE_TUNING_MONITORING)
        {
#ifdef VG_SESSION_SUPPORT
            VGSS_CloseVGSession(pcc);
#endif /* VG_SESSION_SUPPORT */
            /* Send event to DBM and to check if some pending can be established */
            XCSendEventsOnDestruction(xconnection);
            /* Destroy the xconn */
            XCDestroyXConnection(pcc);
        }
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        else if((XCONNTYPE_NULL_CONSUMER == pcc->conn_type) && (SS_NO_SIGNAL_LOCK == pcc->service_state.status))
        {
            /*In case of tuning monitoring enabled, Null consumer switch to alternate FE is stopped incase of primary FE signal loss.
                Check for Reconfig while stopping the tuning monitoring xconn if the xconn is in unlock state.
             */
            XCCheckCommonXconnOnSignalLoss(xconnection);
        }
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCChangeToXconnType
 *  Description   : Change static xconnection managed by PSC into xconnection
 *                    type.
 *                      source locator is also added as an argument to define the xconn type using
 *                      both connection id and source locator.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS XCChangeToXconnType(XCONNID xconn_id, XCONNTYPE * xconn_type, XLOCATOR *src_cfg)
{
    STATUS status = OK;

    switch(xconn_id)
    {
        /*
         * The following cases are added to support 4 tuners and 2 decoders.
         * For Core any combination of tuner and decoder is LIVE_VIEWING.
         * Here T'x' means the 'x'th tuner. LIVE'y' means 'y'th decoder.
         */
        case XCONNID_T1_LIVE:
        case E_XCONNID_T1_LIVE2:
        case XCONNID_T2_LIVE:
        case E_XCONNID_T2_LIVE2:
        case E_XCONNID_T3_LIVE1:
        case E_XCONNID_T3_LIVE2:
        case E_XCONNID_T4_LIVE1:
        case E_XCONNID_T4_LIVE2:
        case E_XCONNID_OTT_ABR1_LIVE1:
            *xconn_type = XCONNTYPE_LIVE_VIEWING;
            break;
#ifdef ENABLE_USBCAM_SUPPORT
        case XCONND_ID_T1_USBCAM_LIVE:
            *xconn_type = XCONNTYPE_USBCAM_LIVE_VIEWING;
        break;
#endif

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        /* If feature not enabled, resources would not be available so fail the xconn */
        case E_XCONNID_LDAI_SCD:
            *xconn_type = XCONNTYPE_LDAI_SCD;
            break;
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

        /* The following are added to support 4 tuners for recording.
         * Similar to above, T'x' means 'x'th tuner is used for recording. */

        case XCONNID_T1_RECORD:
        case XCONNID_T2_RECORD:
        case E_XCONNID_T3_RECORD:
        case E_XCONNID_T4_RECORD:
            *xconn_type = XCONNTYPE_SCHEDULED_RECORD;
            break;

        /* Playback is happening through decoder 'y' which is represented as PLAY'y' */

        case XCONNID_PLAY1:
        case E_XCONNID_PLAY2:
            *xconn_type = XCONNTYPE_PLAYBACK;
            break;

        /* VOD play is happening through decoder 'y' which is represented as PLAY'y' */

        case E_XCONNID_VOD_PLAY1:
        case E_XCONNID_VOD_PLAY2:

#ifdef ENABLE_NWFILE_PLAYBACK
        case E_XCONNID_ABR_VOD_PLAY:
            if(src_cfg->type.ip_program.tag == XLOCATOR_TYPE_IP_PROGRAM_URI)
            {
                *xconn_type = XCONNTYPE_NETWORK_FILE_PLAYBACK;
            }
            else
#endif
            {
                *xconn_type = XCONNTYPE_VOD_PLAYBACK;
            }
            break;


#ifdef ENABLE_CONTENT_STREAMING
        case E_XCONNID_CONTENT_STREAMING: /* Can we change the name ?*/
            *xconn_type = XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK;
            break;
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
        case E_XCONNID_TRANSCODING:
            *xconn_type = XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE;
            break;

        case E_XCONNID_TRANSFER:
            *xconn_type = XCONNTYPE_TRANSFER_TO_NETWORK;
            break;

#endif /* ENABLE_SYNC_AND_GO */

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        case E_XCONNID_HTTPPLAY:
            *xconn_type = XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE;
            break;
#endif /* ENABLE_MEDIA_GATEWAY_CLIENT */

#ifdef ENABLE_MEDIA_GATEWAY
        case E_XCONNID_T1_LIVEHTTP:
        case E_XCONNID_T2_LIVEHTTP:
        case E_XCONNID_T3_LIVEHTTP:
        case E_XCONNID_T4_LIVEHTTP:
        case E_XCONNID_T5_LIVEHTTP:
        case E_XCONNID_T6_LIVEHTTP:
        case E_XCONNID_T7_LIVEHTTP:
        case E_XCONNID_T8_LIVEHTTP:
        case E_XCONNID_T9_LIVEHTTP:
        case E_XCONNID_T10_LIVEHTTP:
        case E_XCONNID_T11_LIVEHTTP:
        case E_XCONNID_T12_LIVEHTTP:
        case E_XCONNID_T13_LIVEHTTP:
        case E_XCONNID_T14_LIVEHTTP:
        case E_XCONNID_T15_LIVEHTTP:
        case E_XCONNID_T16_LIVEHTTP:
            *xconn_type = XCONNTYPE_LIVE_TO_VERTICAL_DEVICE;
            break;

        case E_XCONNID_PLAY_TO_VERTICAL:
            *xconn_type = XCONNTYPE_PLAY_TO_VERTICAL_DEVICE;
            break;

        case E_XCONNID_LIVE_TO_HORIZONTAL:
            *xconn_type = XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE;
            break;

        case E_XCONNID_PLAY_TO_HORIZONTAL:
            *xconn_type = XCONNTYPE_PLAY_DRM_TO_NETWORK;
            break;

#endif /* ENABLE_MEDIA_GATEWAY */

        /* The XCONNID val used for service group discovery*/
        case E_XCONNID_UNDEF:
            *xconn_type = XCONNTYPE_SERVICE_GROUP_DISCOVERY;
            break;
        default:
            status = NOT_OK;
            break;
    }
    return(status);
}

/****************************************************************************
*
*  Function Name : GetXconnIdForStreamFromVerticalDevice
*  Description   : Returns xconn id used for steaming from gateway xconnection
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
XCONNID GetXconnIdForStreamFromVerticalDevice(void)
{
    XCONNID xconnid = E_XCONNID_LAST;

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    xconnid = (XCONNID)E_XCONNID_HTTPPLAY;
#endif /* ENABLE_MEDIA_GATEWAY_CLIENT */

    return xconnid;
}

/****************************************************************************
*
*  Function Name : GetXconnIdForAbrVod
*  Description   : Returns xconn id used for ABR vod
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
XCONNID GetXconnIdForAbrVod(void)
{
    XCONNID xconnid = E_XCONNID_LAST;

#ifdef ENABLE_NWFILE_PLAYBACK
    xconnid = (XCONNID)E_XCONNID_ABR_VOD_PLAY;
#endif /* ENABLE_DRM_ABR */

    return xconnid;
}

/*******************************************************************************
 *
 *  Function Name : XCGetXconnByType
 *  Description   : Returns xconnection corresponding to the given XCONNTYPE
 *                    type.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS XCGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type)
{
    UBYTE i;
    STATUS status = NOT_OK;

    for(i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].conn_type == xconn_type) &&
            (xc_core_connections[i].state != XC_AVAILABLE))
        {
            *xconnection = xc_core_connections[i].xconnection;
            status = OK;
            break;
        }

    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetXconnByType
 *  Description   : Returns xconnection corresponding to the given XCONNTYPE
 *                    type, which is greater than the sate XC_PENDING.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type)
{
    UBYTE i;
    STATUS status = NOT_OK;

    for(i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].conn_type == xconn_type) &&
            (((XCONNTYPE_NULL_CONSUMER == xconn_type) &&
                (xc_core_connections[i].state >= XC_ESTABLISHED)) /* ULive02216359 As NULL Consumer will not go above XC_ESTABLISHED */
                || (xc_core_connections[i].state > XC_ESTABLISHED)))
        {
            *xconnection = xc_core_connections[i].xconnection;
            status = OK;
            break;
        }
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCGetCoreConnectionByPmtHandle
 *  Description   :
 *
 *  Parameters    :
 *        XC_CONSUMER*: consumer to be updated with XLOCATOR info.
 *        XLOCATOR*: info to be loaded.
 *  Changes       : None.
 *  Returns       : void
 *
 ******************************************************************************/
STATUS XCGetCoreConnectionByPmtHandle(HANDLE handle, CORE_CONNECTION **pcc)
{
    USHORT i;
    STATUS status = NOT_OK;

    *pcc = NULL;

    for(i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((!HANDLE_CMP(handle, xc_core_connections[i].service_state.pmt_handle)) &&
            (xc_core_connections[i].state != XC_AVAILABLE))
        {
            *pcc = &xc_core_connections[i];
            status = OK;
            break;
        }
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCNotifyXconnStatusToApp
 *  Description   : Notify application the status of the xconnection: creation,
 *                    destruction and so on.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: xconn structure.
 *        XCONNSTATUS xc_status: status to be notified.
 *  Changes       : None.
 *  Returns       : void
 *
 ******************************************************************************/
static void XCNotifyXconnStatusToApp(CORE_CONNECTION *pcc, XCONNSTATUS xc_status)
{
    PL_XCONNECTION_NEW_STATUS pl_xconn_status;

    pl_xconn_status.xconnection = pcc->xconnection;
    pl_xconn_status.xconn_type = pcc->conn_type;
    pl_xconn_status.xconn_status = xc_status;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCNotifyXconnStatusToApp","XCONN_DBG - at[%u] XCNotifyXconnStatusToApp xconn %d status %d", OSTimeGet(), pcc->xconnection, xc_status ));
    AMSMGR_GenerateNewXCStatus(&pl_xconn_status, GetFrontEndID(pcc->xconnection));

    /* Notify only NULL-consumer creation/destruction. Other notifications
    are done through the PSC */
    if (pcc->conn_type == XCONNTYPE_NULL_CONSUMER)
    {
        OSQEasyPost((void *)&pl_xconn_status, (UBYTE)sizeof(PL_XCONNECTION_NEW_STATUS),
            APP_EV_QUEUE, SVM_TASK, APP_TASK, EV_XCONNECTION_NEW_STATUS);
    }
}

/*******************************************************************************
 *
 *  Function Name : XCGetSharedProducerIndex
 *  Description   : Gets the Shared index from the producer resource.
 *
 *  Parameters    :
 *        CORE_CONNECTION *pcc: xconn structure.
 *        UBYTE shared_index: Shared index from the producer resource
 *  Changes       : None.
 *  Returns       : OK - If Given Core connection is part of the producer
 *                  resource being shared
 *                  NOT_OK - Given Core connection structure in not found
 *                  in the shared Producer resource
 *
 ******************************************************************************/
STATUS XCGetSharedProducerIndex(CORE_CONNECTION *pcc, UBYTE *shared_index)
{
    UBYTE i = 0;
    STATUS status = NOT_OK;

    if (pcc != NULL)
    {
        /* find out the index of the xconnection in case the producer is being shared */
        for (i=0; i<MAX_XCONN_SHARING_PRODUCER; i++)
        {
            if (pcc->pprod->pcc[i] == pcc)
            {
                *shared_index = i;
                status = OK;
                break;
            }
        }
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : StopRecXConnections
 *  Description   : Called to stop all current rec xconnections when we are
 *                  about to do a forced dld
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void StopRecXConnections(void)
{
    SVM_PL_SYNC_RETURN returned_payload;
    ULONG ret_ev;

    /*
    * Need to do a sync post so that the dld task
    * is held up until the xconnections are stopped
    */
    OSQEasyPostSync(NULL,
                    0,
                    SVM_EV_QUEUE,
                    DLD_TASK,
                    SVM_TASK,
                    SVM_EV_STOP_REC_XCONN,
                    &ret_ev,
                    &returned_payload,
                    sizeof(returned_payload));
}

/*******************************************************************************
 *
 *  Function Name : ActionStopRecXConnections
 *  Description   : Called as a result of a forced dld.
 *                  We should stop all current rec xconnections so that when we
 *                  restart, we are able to continue any recordings that are
 *                  were taking place before the dld.
 *
 *  Parameters    : payload - not used
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
STATUS ActionStopRecXConnections(void *payload)
{
    CORE_CONNECTION *pcc;
    STATUS status;
    UBYTE indx;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    payload = payload; /*To remove Lint warning 715*/

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopRecXConnections","XCONN_DBG - at[%u] ActionStopRecXConnections", OSTimeGet() ));
    for (indx = 0; indx < MAX_XCONNECTIONS; indx++)
    {
        if (xc_core_connections[indx].state > XC_ESTABLISHED)
        {
            /* Get CORE_CONNECTION structure */
            if (XCGetCoreConnection(xc_core_connections[indx].xconnection, &pcc) == OK)
            {
                if (pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD)
                {
                    status = XCStopXconnection(pcc, XC_ESTABLISHED);

                    if (status == OK)
                    {
#ifdef ENABLE_MHC_SUPPORT
                        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                        {
                            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
                            {
                                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)(xc_core_connections[indx].xconnection, XCONN_STOP_RESULT_OKAY);
                            }
                        }
#else
                        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
                        {
                            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(xc_core_connections[indx].xconnection, XCONN_STOP_RESULT_OKAY);
                        }
#endif
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopRecXConnections", "Notify stopped %d", xc_core_connections[indx].xconnection));
                    }
                }
            }
        }
    }

    return (OK);
}


/*
 * General comment for PMT Semaphore: pmt_avail_sem
 * Need to use a semaphore to signal that the PMT has arrived.
 * It is used exclusively to hold up APISelectComponent() while the PMT is acquired
 * Only pend in Live xconnections that have got access to the demux in XCInitXConnResources()
 * Released either in ActionServicePmtStatus() or XCDestroyXConnection()
 * Only want to post it once so we check that its not released already in PostPMTSemaphore()
 */

 /*******************************************************************************
 *
 *  Function Name : InitPMTSemaphore
 *  Description   : Init pmt sem and count
 *                  pmt_avail_count used so we don't post back more than once.
 *
 *  Parameters    :
 *  Changes       : pmt_avail_sem, pmt_avail_count
 *  Returns       :
 *
 ******************************************************************************/
void InitPMTSemaphore(void)
{
    pmt_avail_sem = OSSemCreate(1);
    pmt_avail_count = 1;
}

/*******************************************************************************
*
*  Function Name : PendPMTSemaphore
*  Description   :
*
*  Parameters    : USHORT timeout - units of 10ms
*  Changes       : pmt_avail_sem, pmt_avail_count
*  Returns       : OK if OS_NO_TIMEOUT else NOT_OK
*
******************************************************************************/

STATUS PendPMTSemaphore(USHORT timeout)
{
    UBYTE err;

    OSSemPend(pmt_avail_sem, timeout, &err);

    if (err == OS_NO_TIMEOUT)
    {
        if (pmt_avail_count != 0)
        {
            pmt_avail_count--;
        }
        return (OK);
    }
    else
    {
        return (NOT_OK);
    }
}

/*******************************************************************************
*
*  Function Name : PostPMTSemaphore
*  Description   :
*                   Only post back if pending: pmt_avail_count == 0
*                   Can post from 2 places:
*                   ActionServicePMTStatus() or XCDestroyXConnection()
*  Parameters    :
*  Changes       : pmt_avail_sem, pmt_avail_count
*  Returns       :
*
******************************************************************************/

void PostPMTSemaphore(void)
{
    if (pmt_avail_count == 0)
    {
        pmt_avail_count++;
        OSSemPost(pmt_avail_sem);
    }
}

/*******************************************************************************
*
*  Function Name : XCGetDecXconnection
*  Description   : This function returns the xconnection associated with the primary context
*
*  Parameters    :None
*  Changes       : None
*  Returns       :XCONNECTION
*
******************************************************************************/
XCONNECTION XCGetDecXconnection(void)
{
    UBYTE i;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    CONTEXT *context_data = NULL;

    XCGetLock();

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state > XC_ESTABLISHED) &&
            ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING) ||
#ifdef ENABLE_USBCAM_SUPPORT
             (xc_core_connections[i].conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) ||
#endif
             (xc_core_connections[i].conn_type == XCONNTYPE_PLAYBACK) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_VOD_PLAYBACK) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)))
        {
            /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
            if(OK == CONTEXT_GetContextByXconnection(xc_core_connections[i].xconnection,&context_data))
            {
                if(context_data->b_primary)
                {
                    xconnection = xc_core_connections[i].xconnection;
                    break;
                }
            }
        }
    }

    XCFreeLock();

    return(xconnection);
}

/*******************************************************************************
 *
 *  Function Name : XCQueryStreamComponent
 *  Description   : Returns status and Pid of an elementary stream within an xconnection.
 *
 *  Parameters    : XCONNECTION xconnection IN
 *                  MW_XSTREAM_TYPE psc_stream_type IN
 *                  COMPONENT_STATUS *comp_status OUT
 *                  USHORT *pid OUT
 *  Changes       : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
STATUS XCQueryStreamComponent(XCONNECTION xconnection,
                              XSTREAM_TYPE psc_stream_type,
                              COMPONENT_STATUS *comp_status,
                              USHORT *pid)
{
    CORE_CONNECTION *pcc;
    CONSUMER_CLASS *cons_class;
    STATUS status = NOT_OK;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        /* status = (*(pcc->pcons->get_comp_info))(pcc->pcons, psc_stream_type,
        comp_status, pid); */
        if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
        {
            status = cons_class->get_comp_info(pcc->pcons, psc_stream_type, comp_status, pid);
        }
    }

    return status;
}



/*******************************************************************************
 *
 *  Function Name : XCGetStreamComponentInfo
 *  Description   : Returns component info for the specified xconnection.
 *
 *  Parameters    : XCONNECTION xconnection IN
 *                  MW_STREAM_COMPONENT_REF *pComponent_ref IN
 *                  XSTREAM_COMPONENT_INFO *pComponent_info OUT
 *                  XBOOL *pIs_available OUT
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS XCGetStreamComponentInfo(XCONNECTION             xconnection,
                                MW_STREAM_COMPONENT_REF *pComponent_ref,
                                XSTREAM_COMPONENT_INFO  *pComponent_info,
                                XBOOL                   *pIs_available)
{
    STATUS status   = OK;
    CORE_CONNECTION *pcc;
    UBYTE           stream_type = 0;
#if defined(ENABLE_XADS_SUPPORT) || defined(ENABLE_DAI_SDK_SESSION)
    ULONG           sub_stream_type;
#endif /* ENABLE_XADS_SUPPORT || ENABLE_DAI_SDK_SESSION */
    USHORT          es_pid = 0;
    DESCRIPTOR_TAGS stream_content = DT_RESERVED_0;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        switch (pComponent_ref->stream_type)
        {
            case MW_XSTREAM_VIDEO_T:
                /*
                 * stream_type is assigned to MPEG_2_VIDEO as input to ExtractStreamComponentInfo
                 * to say it search of the video stream in the PMT.
                 * and it will return the original video type
                 */
                stream_type     = MPEG_2_VIDEO;
                break;

            case MW_XSTREAM_AUDIO_T:
                /*
                 * stream_type is assigned to MPEG_2_AUDIO as input to ExtractStreamComponentInfo
                 * to say it search of the audio stream in the PMT
                 * and it will return the original audio type of the first audio encountered
                 */
                stream_type     = MPEG_2_AUDIO;
                break;

#ifdef ENABLE_BDL_SUPPORT
            case MW_XSTREAM_CNP_T:
            {
                stream_type     = PRIVATE_SECTIONS;
            }
            break;
#endif /* ENABLE_BDL_SUPPORT */

#if defined(ENABLE_XADS_SUPPORT) || defined(ENABLE_DAI_SDK_SESSION)
            case MW_XSTREAM_DATA_T:
                if(pComponent_ref->stream_subtype == (XULONG)MW_XSUBSTREAM_SAD)
                {
                    stream_type     = STREAM_PRIVATE_DATA;
                    sub_stream_type = SAD_SUB_STREAM_TYPE;
                }
                else if(pComponent_ref->stream_subtype == (XULONG)MW_XSUBSTREAM_SCTE_RULES)
                {
                   stream_type = STREAM_SPLICE_INFO;
                    sub_stream_type = CUE_STREAM_TYPE_RULES;
                }
                else if(pComponent_ref->stream_subtype == (XULONG)MW_XSUBSTREAM_SCTE_SPLICE)
                {
                    stream_type = STREAM_SPLICE_INFO;
                    sub_stream_type = CUE_STREAM_TYPE_SPLICE;
                }
                else
                {
                    status  = NOT_OK;
                }
                break;
#endif /* ENABLE_XADS_SUPPORT || ENABLE_DAI_SDK_SESSION */

            default:
                status  = NOT_OK;
                break;
        }

        if (status == OK)
        {
#if defined(ENABLE_XADS_SUPPORT) || defined(ENABLE_DAI_SDK_SESSION)
            if((pComponent_ref->stream_type == MW_XSTREAM_DATA_T)
                && ( ((XULONG)MW_XSUBSTREAM_SCTE_RULES == pComponent_ref->stream_subtype)
                    || ((XULONG)MW_XSUBSTREAM_SCTE_SPLICE == pComponent_ref->stream_subtype)
                    || ((XULONG)MW_XSUBSTREAM_SAD == pComponent_ref->stream_subtype))
             )
            {
                status = ExtractPrivateStreamComponentInfo(
                            XCGetServiceId(pcc),
                            xconnection,
                            &stream_type,
                            &sub_stream_type,
                            &stream_content,
                            &es_pid);
            }
            else
#endif /* ENABLE_XADS_SUPPORT || ENABLE_DAI_SDK_SESSION */
            {
                status = ExtractStreamComponentInfo(
                            XCGetServiceId(pcc),
                            xconnection,
                            &stream_type,
                            &stream_content,
                            &es_pid);
            }
        }
        if (OK == status)
        {
            *pIs_available = XTRUE;

            pComponent_info->pid                        = es_pid;
            pComponent_info->component_data.stream_pid  = es_pid;

            switch (stream_type)
            {
                case MPEG_1_VIDEO:
                {
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_VIDEO_ISO_11172_2;
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_VIDEO_SD;
                }
                    break;

                case MPEG_2_VIDEO:
                {
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_VIDEO_H262;
                    /* ??? how about HD video */
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_VIDEO_SD;
                }
                    break;

                case MPEG_4_VIDEO:
                {
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_VIDEO_H264;
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_VIDEO_SD;
                }
                    break;

                case HEVC_VIDEO:
                {
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_VIDEO_H265;
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_VIDEO_SD;
                }
                break;

                /* ??? XTV has to come up for MPEG 4 P2 VIDEO  */
                case MPEG_4_PART2_VIDEO:
                {
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_UNDEF;
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_UNDEF;
                }
                    break;

                case MPEG_1_AUDIO:
                {
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3;
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_UNDEF;
                }
                    break;

                case MPEG_2_AUDIO:
                {
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3;
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_UNDEF;
                }
                    break;

                case MPEG_4_AUDIO:
                {
                    /* ??? XTV has to come up for MPEG 4 AUDIO  */
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_UNDEF;
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_UNDEF;
                }
                    break;

                case MPEG_4_AAC_AUDIO:
                case MPEG_2_AAC_AUDIO:
                {
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_AUDIO_AAC;
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_UNDEF;
                }
                    break;

                case STREAM_ATSC_AC3:
                {
                    pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_AUDIO_AC3;
                    pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_UNDEF;
                }
                    break;

                case STREAM_PRIVATE_DATA:
                case STREAM_ATSC_AC3_PLUS:
                {
                    if (stream_content == DT_AC3_DVB_AUDIO_STREAM)
                    {
                        pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_AUDIO_AC3;
                        pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_UNDEF;
                    }
                    /*CQ 1115002 */
                    else if(stream_content == DT_AC3_PLUS_DVB_AUDIO_STREAM)
                    {
                        pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_AUDIO_EAC3;
                        pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_UNDEF;
                    }
                    /* ??? AAC is not handled */
                }
                    break;

                case PRIVATE_SECTIONS:
                {
                    if (stream_content == DT_DATA_BROADCAST_ID)
                    {
                        pComponent_info->encoding_type  = XSTREAM_ENCODING_TYPE_UNDEF;
                        pComponent_info->definition_type= XSTREAM_DEFINITION_TYPE_UNDEF;
                    }
                }
                break;
            }
        }
        else
        {
            *pIs_available  = XFALSE;
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetStreamComponentInfo", "Failed for XC %u", xconnection));
        *pIs_available  = XFALSE;
        status = NOT_OK;
    }

    return (status);
}


/*********************************************************************
 * Function:     XCGetXconnId
 *
 * Description: returns STATIC PSC xconn id for the given xconnection
 *
 * Parameters:
 *        XCONNECTION: dynamic connection
 *        XCONNTYPE: xconnection type
 * Changes: None
 * Returns:
 *        OK : if conn_id has the information.
 *        NOT_OK: xconnection is not valid.
 *
 *********************************************************************/
STATUS XCGetXconnId(XCONNECTION xconnection, XCONNID *conn_id)
{
    STATUS status = NOT_OK;
    SHORT i;

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state > XC_AVAILABLE) &&
            (xc_core_connections[i].xconnection == xconnection))
        {
            *conn_id = xc_core_connections[i].conn_id;
            status = OK;
        }
    }

    return(status);
}

/****************************************************************************
 *  Function Name : GetFrontEndID
 *  Description   : Returns the tuner id used for Core Connection
 *  Parameters    : IN: CORE CONNECTION Reference
 *  Changes       : None
 *  Returns       : Tuner ID
 ******************************************************************************/
ULONG GetFrontEndID(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc;

    ULONG tuner_id = 0xFFFFFFFF;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        if ((pcc->conn_type != XCONNTYPE_PLAYBACK)
        && (pcc->conn_type != XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
        && (pcc->conn_type != XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
        &&  (pcc->pprod != NULL)
#ifdef ENABLE_USB_FRONTEND_SUPPORT /*CQ 01121241*/
            &&
            ((((XC_FRONTEND_PRODUCER *)(pcc->pprod))->prod_dev_state == PROD_DEV_INT)
            || (((XC_FRONTEND_PRODUCER *)(pcc->pprod))->prod_dev_state == PROD_DEV_EXT_CONNECTED))
#endif
            )
        {
             tuner_id = pcc->pprod->prod_device.dev_no;
        }
    }
    return tuner_id;
}

/****************************************************************************
 *  Function Name : ConvertXLocatorToDVB
 *  Description   : converts XLOCATOR to DVB event reference
 *  Parameters    : IN : ptr to event_ref
 *                  OUT: ptr to dvb_event_ref
 *  Changes       :
 *
 *  Returns       : OUT parameter
 ******************************************************************************/
void ConvertXLocatorToDVB(const XLOCATOR_EVENT *event_ref, DVB_EVENT_REF *dvb_event_ref)
{
    XUSHORT temp;

    temp = (XUSHORT)(event_ref->original_network_id[0]);
    dvb_event_ref->original_network_id = (XUSHORT)((temp<<8) | (event_ref->original_network_id[1]));

    temp = (XUSHORT)(event_ref->transport_stream_id[0]);
    dvb_event_ref->transport_stream_id = (XUSHORT)((temp<<8) | (event_ref->transport_stream_id[1]));

    temp = (XUSHORT)(event_ref->service_id[0]);
    dvb_event_ref->service_id = (XUSHORT)((temp<<8) | (event_ref->service_id[1]));

    temp = (XUSHORT)(event_ref->event_id[0]);
    dvb_event_ref->event_id = (XUSHORT)((temp<<8) | (event_ref->event_id[1]));
}

/****************************************************************************
 *  Function Name : ConvertDVBtoXLocator
 *  Description   : Converts DVB event reference to XLOCATOR.
 *  Parameters    : IN : ptr to dvb_event_ref
 *                  OUT: ptr to xlocator event_ref
 *
 *  Returns       : void
 ******************************************************************************/
void ConvertDVBtoXLocator(DVB_EVENT_REF *dvb_event_ref, XLOCATOR_EVENT *event_ref)
{
    event_ref->service_id[0] = (XUCHAR)((dvb_event_ref->service_id)>> 8);
    event_ref->service_id[1] = (XUCHAR)(dvb_event_ref->service_id);

    event_ref->transport_stream_id[0] = (XUCHAR)((dvb_event_ref->transport_stream_id)>>8);
    event_ref->transport_stream_id[1] = (XUCHAR)(dvb_event_ref->transport_stream_id);

    event_ref->original_network_id[0] = (XUCHAR)((dvb_event_ref->original_network_id)>>8);
    event_ref->original_network_id[1] = (XUCHAR)(dvb_event_ref->original_network_id);

    event_ref->event_id[0] = (XUCHAR)((dvb_event_ref->event_id)>>8);
    event_ref->event_id[1] = (XUCHAR)(dvb_event_ref->event_id);
}

/****************************************************************************
 *  Function Name : XCGetCurrentTransportRef
 *  Description   : Returns status and current transport reference of the xconnection.
 *  Parameters    : XCONNECTION xconnection IN
 *                  TRANSPORT_REF *transport_ref OUT
 *  Changes       : None
 *
 *  Returns       : BOOLEAN
 ******************************************************************************/
STATUS XCGetCurrentTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref)
{
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;

    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        GetCurrentTransportRef(pcc, transport_ref);
        status = OK;
    }

    return (status);
}

/****************************************************************************
 *  Function Name : APIGetCurrentTransportRef
 *  Description   : Returns status and current transport reference of the xconnection.
 *  Parameters    : XCONNECTION xconnection IN
 *                  TRANSPORT_REF *transport_ref OUT
 *  Changes       : None
 *
 *  Returns       : BOOLEAN
 ******************************************************************************/
STATUS APIGetCurrentTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref)
{
    STATUS status = NOT_OK;
    XCONNTYPE xconn_type;

    status = XCGetCurrentTransportRef(xconnection,transport_ref);
    XCGetXconnType(xconnection,&xconn_type);
    if(transport_ref->transport_stream_id == 0 && xconn_type == XCONNTYPE_TUNING_MONITORING)
    {
        status = XCGetCurrentTransportRef(NULL_CONSUMER_XCONNECTION,transport_ref);
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ActionPatAcquired
 *  Description   : Calls the Notify Connected Call-back registered for Service Group
 *                  Discovery XConnection when it gets connected successfully.
 *
 *  Parameters    : IN: * payload
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
STATUS ActionPatAcquired(void *payload)     /* Service Group Discovery */
{
    CORE_CONNECTION *pcc = NULL;
    XCONNTYPE xconn_type = XCONNTYPE_LIVE_VIEWING;
    STATUS status = NOT_OK;
#ifdef SERVICE_GRP_DISCOVERY
    SERVICE_REF service_ref;
    BOOLEAN vod_serive_reference = FALSE;
    XCONNECTION xconnection;
#endif
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    status = XCGetXconnType(((SVM_PL_PAT_STATUS *)payload)->xconnection, &xconn_type);
    if(OK == status)
    {
        switch(xconn_type)
        {
            case XCONNTYPE_SERVICE_GROUP_DISCOVERY:
            {
                status = XCGetCoreConnection(((SVM_PL_PAT_STATUS *)payload)->xconnection, &pcc);
                if(OK == status)
                {
                    switch(((SVM_PL_PAT_STATUS *)payload)->pat_status)
                    {
                        case PAT_ACQUIRED:
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPatAcquired", "Notifying of PAT's arrival"));
                            /* Notify Xconnection OK for Service Group Id*/
#ifdef ENABLE_MHC_SUPPORT
                            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                            {
                                (void)(pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)
                                      (pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
                            }
#else
                            (void)(pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)
                                      (pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
#endif
                            break;
                         }

                         case PAT_TIMED_OUT:
                         default:
                         {
                             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPatAcquired", "pat_status = ERROR/TIMEOUT"));
#ifdef ENABLE_MHC_SUPPORT
                            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
                            {
                                (void)(pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)
                                  (pcc->xconnection, XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED);
                            }
#else
                             (void)(pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)
                                      (pcc->xconnection, XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED);
#endif
                            break;
                         }
                    }

                }
                break;
            }
            /* for other than Service Group Discovery Xconnection....just return OK*/
            default:
            {
#ifdef SERVICE_GRP_DISCOVERY
                xconnection = ((SVM_PL_PAT_STATUS *)payload)->xconnection;
                if((OK == XCGetCurrentServiceRef(xconnection,&service_ref)) &&
                   (OK == CheckIfSerRefereciIsVODRef(&service_ref,&vod_serive_reference)) &&
                   (TRUE == vod_serive_reference))
                {
                    switch(((SVM_PL_PAT_STATUS *)payload)->pat_status)
                    {
                        case PAT_ACQUIRED:
                        {
                           UpdateServiceGroupID(PAT_ACQUIRED,xconnection,((SVM_PL_PAT_STATUS *)payload)->vod_barker_ts_id);
                           CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPatAcquired", "Notifying of PAT's arrival"));
                            break;
                        }
                        case PAT_TIMED_OUT:
                        default:
                        {
                            UpdateServiceGroupID(PAT_TIMED_OUT,xconnection,((SVM_PL_PAT_STATUS *)payload)->vod_barker_ts_id);
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPatAcquired", "pat_status = ERROR/TIMEOUT"));
                            break;
                        }
                    }
                }
#endif
                status = OK;
                break;
            }
        }

    }
    return status;
}

/* GET - IP  CQ1134276 */
/****************************************************************************
 *  Function Name : XCIsIPMEProducer
 *  Description   :  This function will return TRUE the producer type is IP/ME-FE otherwise
 *              it will return FALSE
 *  Parameters    : XCONNECTION xconnection IN
 *  Changes       : CQ679078
 *
 *  Returns       : BOOLEAN
 ******************************************************************************/
BOOLEAN XCIsIPMEProducer(XCONNECTION xconn)
{
    CORE_CONNECTION *pccon = NULL;
    BOOLEAN status=FALSE;

    XCGetLock();
    /* If the front ebd type is PDT_IPFRONTEND then return TRUE. */
    if((XCGetCoreConnection(xconn, &pccon) == OK) && (NULL != pccon->pprod) &&
        ((pccon->pprod->selected_fe == PDT_IPFRONTEND) ||
         (pccon->pprod->selected_fe == PDT_MEMORYFRONTEND))
      )
    {
        status = TRUE;
    }
    XCFreeLock();

    return(status);
}

/****************************************************************************
 *  Function Name : XCGetDeliveryDesc
 *  Description   : Returns status and current delivery desc of the xconnection.
 *  Parameters    : XCONNECTION xconnection IN
 *                  DELIVERY_DESC *delivery OUT
 *  Changes       : None
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS XCGetDeliveryDesc(XCONNECTION xconnection, DELIVERY_DESC *delivery)
{
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;

    if ((XCGetCoreConnection(xconnection, &pcc) == OK) && (pcc->pprod != NULL))
    {
        GetCurrentDelivery(pcc, delivery);
        status = OK;
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : XCConstructDeliveryDescriptor
 *  Description   : Constucts the IP delivery descriptor from NW File playback delivery
 *                          which is in the form of URL
 *
 *  Parameters    : IP_DELIVERY_DESC_EX : pointer to delivery URL
 *                  DELIVERY_DESC * : pointer to delivery descriptor
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
/* GET - IP  CQ1134276 */
STATUS ConstructDeliveryDescriptor(IP_DELIVERY_DESC_EX *this_delivery,DELIVERY_DESC *delivery)
{
    ULONG ip = 0;
    USHORT port=0;
    STATUS status = NOT_OK;

    delivery->network.ip.stream_type = IP_STREAM_TYPE_AV;
    delivery->network.ip.address_type = 0;
    delivery->network.ip.address.ip_address.type = IPV4_ADDRESS_TYPE;

    if( ExtractIP(this_delivery->delivery_prop.udp_plbk_property.url, &ip) == OK )
    {
        delivery->network.ip.address.ip_address.address.IPv4_Address = ip;

        if( ExtractPort(this_delivery->delivery_prop.udp_plbk_property.url, &port) == OK )
        {
            delivery->network.ip.port = port;
            status = OK;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ExtractIP
 *  Description      : Extracts the IP address from the URL
 *
 *  Parameters      : [IN]UBYTE * : url containing IP address
 *                           [OUT]ULONG * : pointer to IP address after extracting from URL
 *  Changes          :
 *  Returns            : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS ExtractIP(UBYTE *url, ULONG *ip)
{
    BYTE *temp = NULL;
    UBYTE ip_address[MAX_IPV4_ADDR_LENGTH] = {0};
    UBYTE i = 0;
    STATUS ret_status = NOT_OK;

    temp = (BYTE*)strstr((const char*)url,"udp_bind_address=");
    if(temp != NULL )
    {
        temp = (BYTE*)(temp + strlen("udp_bind_address=") + 1);

        if( temp != NULL )
        {
            while( *temp != '"')
            {
                ip_address[i] = *temp;
                temp++;
                i++;
            }
            ip_address[i] = '\0';
            *ip = inet_aton((char *)ip_address);
            ret_status = OK;
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : ExtractPort
 *  Description      : Extracts the Port from the URL
 *
 *  Parameters      : [IN]UBYTE * : url containing Port
 *                           [OUT]USHORT * : pointer to port after extracting from URL
 *  Changes          :
 *  Returns            : OK/NOT_OK
 *
 ******************************************************************************/

static STATUS ExtractPort(UBYTE *url, USHORT *port)
{
    BYTE *temp = NULL;
    UBYTE i = 0;
    BYTE p_array[MAX_PORT_STR_LEN];
    STATUS ret_status = NOT_OK;

    temp = (BYTE*)strstr((const char*)url,"udp_bind_port=");
    if( temp != NULL )
    {
        temp = (BYTE*)(temp + strlen("udp_bind_port=") + 1);

        if( temp != NULL )
        {
            while( *temp != '"' )
            {
                p_array[i] = *temp;
                temp++;
                i++;
            }
            p_array[i] = '\0';
            *port = atoi((const char*)p_array);
            ret_status = OK;
        }
    }

    return ret_status;

}

/*******************************************************************************
 *  Function Name : UpdateNullConsumerWithRegisteredTS
 *  Description   : This function is called to update the null consumer with
 *                  registered transponder.
 *  Parameters:   :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void UpdateNullConsumerWithRegisteredTS(void)
{
    STATUS status = OK;
    DELIVERY_DESC delivery = { 0 };
    SERVICE_REF ts_ref;
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateNullConsumerWithRegisteredTS",
                      "delivery desc with onid: %d tsid:%d",
                      registered_home_ts[0].original_network_id,
                      registered_home_ts[0].transport_stream_id));

    delivery.tag = GetNULLConsumerDescriptorTag();
    ts_ref.original_network_id = registered_home_ts[0].original_network_id;
    ts_ref.transport_stream_id = registered_home_ts[0].transport_stream_id;

    status = GetDeliveryDescriptor(&ts_ref, &delivery);
    if ( status == OK )
    {
        /* The descriptors of the registered transponder is available in the updated
              * NIT. Hence copy the same to the global variable: null consumer descriptor */
        UpdateNULLConsumerDescriptor(&delivery);
        null_network_id = registered_home_ts[0].original_network_id;
        null_ts_id = registered_home_ts[0].transport_stream_id;
    }
}

/* GET - IP  CQ1134276 */

/*******************************************************************************
 *  Function Name : IsNullConsumerOnRegisteredTS
 *  Description   : This function is called to check if the null consumer is on the
 *                  registered transponder. The functions compares the global variable
 *                  null_consumer_descriptor with another global variable:
 *                  registered_home_ts in which registered ts_id and nwk_id are stored.
 *  Parameters:   :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
static BOOLEAN IsNullConsumerOnRegisteredTS(void)
{
    BOOLEAN nullConsOnRegisteredTS = FALSE;
    SERVICE_REF transport_ref;
    UBYTE i = 0;

    if(TRUE == IsNITActualAvailable())
    {
        if ( MatchDeliveryDescriptor(&null_consumer_descriptor,&transport_ref) == TRUE )
        {
            for (i = 0; i < num_of_ts_id_registered; i++)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNullConsumerOnRegisteredTS", "TS_ID: %d N_ID: %d",
                                    registered_home_ts[i].transport_stream_id, registered_home_ts[i].original_network_id));
                if ((transport_ref.transport_stream_id == registered_home_ts[i].transport_stream_id)
                    && (transport_ref.original_network_id == registered_home_ts[i].original_network_id))
                {
                    nullConsOnRegisteredTS = TRUE;
                    break;
                }
            }
        }
    }
    else
    {
        /*This case should not usually happen. We will end up here only if SI Monitoring TS is registered before we get NIT.
        For now say that Null consumer is on Home TS so that Null consumer will survive to get the NIT from stream.
        We should initiate XCCheckNullConsumer() once NIT arrives*/
        nullConsOnRegisteredTS = TRUE;
    }
    if((FALSE == nullConsOnRegisteredTS) && (num_of_ts_id_registered > 0))
    {
        UpdateNullConsumerWithRegisteredTS();
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNullConsumerOnRegisteredTS", "returns: %d", nullConsOnRegisteredTS));
    return (nullConsOnRegisteredTS);
}


/****************************************************************************
 *  Function Name : XCGetConsumerLocatorTag
 *  Description   : Returns the consumer locator tag of the xconnection.
 *  Parameters    : XCONNECTION xconnection IN
 *                  UCHAR *cons_locator_tag OUT
 *  Changes       : None
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS XCGetConsumerLocatorTag(XCONNECTION xconnection, UBYTE *cons_locator_tag )
{
    CORE_CONNECTION *pcc;
    STATUS ret_status = NOT_OK;

    if(XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        *cons_locator_tag = pcc->dest_cfg.type.event.tag;
        ret_status = OK;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : XCGetXconnOfServiceByType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS XCGetXconnOfServiceByType (XCONNECTION *xconnection,  SERVICE_REF* serv_ref, XCONNTYPE conn_type)
{
    UBYTE i;
    STATUS status = NOT_OK;
    DVB_EVENT_REF xconn_event_ref = {0};

    (void)XCGetLock();
    for(i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if((xc_core_connections[i].state >= XC_CONFIGURED) &&
           (xc_core_connections[i].conn_type == conn_type))
        {
#ifndef ENABLE_MEDIA_GATEWAY_CLIENT
            ConvertXLocatorToDVB(&(xc_core_connections[i].src_cfg.type.event), &xconn_event_ref);

            if ((xconn_event_ref.service_id == serv_ref->service_id) &&
                 (xconn_event_ref.transport_stream_id == serv_ref->transport_stream_id)&&
                 (xconn_event_ref.original_network_id == serv_ref->original_network_id))
            {
                *xconnection = xc_core_connections[i].xconnection;
                status = OK;
                break;
            }
#else
            SERVICE_REF     serv;

            serv.service_id = 0;
            serv.transport_stream_id = 0;
            serv.original_network_id = 0;

            HNSM_GetServiceRefFromGatewayContentURI(xc_core_connections[i].src_cfg.type.ip_program.data.uri, &serv);

            if ((serv.service_id == serv_ref->service_id) &&
                 (serv.transport_stream_id == serv_ref->transport_stream_id)&&
                 (serv.original_network_id == serv_ref->original_network_id))
            {
                *xconnection = xc_core_connections[i].xconnection;
                status = OK;
                break;
            }

#endif
        }
    }
    (void)XCFreeLock();
    return status;
}

/*********************************************************************
 * Function:     XCCheckAnyXconnectionActive
 *
 * Description: checks if there are any active xconnections other than
 *              null consumer xconnection
 * Parameters:  None
 * Changes:     None
 * Returns:     returns TRUE if any active xconnections are present
 *
 *********************************************************************/
BOOLEAN XCCheckAnyXconnectionActive(void)
{
    UBYTE i;
    BOOLEAN ret_val = FALSE;
    (void)XCGetLock();
    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state >= XC_PENDING) &&
            ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_VERTICAL_DEVICE) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_PLAY_TO_VERTICAL_DEVICE) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_PLAY_DRM_TO_NETWORK) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_PLAYBACK) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_VOD_PLAYBACK) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK) ||
#ifdef ENABLE_USBCAM_SUPPORT
             (xc_core_connections[i].conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) ||
#endif
             (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD)))
        {
            ret_val = TRUE;
            break;
        }
    }
    (void)XCFreeLock();

    return(ret_val);
}

/*******************************************************************************
 *
 *  Function Name : XCHandleNullConsumerOnDisabledTuner
 *  Description   : This function handles null consumer on a disabled tuner:
 *                       -  if Stepscan/Eiitscan is in progress using the tumer, it is stopped.
 *                       -  if null consumer is using the tuner, destroy it and try to re-create it on another
 *                           tuner
 *
 *  Parameters    : IN: CORE_CONNECTION *pcc
 *                         IN: BOOLEAN handle_only_null : if TRUE will handle only null consumer xconn by destroying
 *                         and trying to re-create on another tuner. This variable is required because when the
 *                         tuner count is reduced via APISetNumberOfTuners, it is required that the App
 *                         kill all xconns (live, rec, scan, tuning monitoring), before setting the number of tuners
 *                         to Core. In such a case Core will only handle null consumer.
 *                         If FALSE, will handle scan as well. This is required when and external tuner is disabled.
 *
 *  Returns       :  STATUS status
 ******************************************************************************/
 STATUS XCHandleNullConsumerOnDisabledTuner(CORE_CONNECTION *pcc, BOOLEAN handle_only_null)
{
    STATUS ret_status = OK;
    XCONNECTION ref_xconn = XCONNECTION_INVALID;

#ifdef EITSC_SCAN_SUPPORT
    SVM_PL_EITSC_SCANCODE payload_eitscan;
#endif /* EITSC_SCAN_SUPPORT */

    UBYTE dummy_pl;
    BOOLEAN is_hybrid_scan = TRUE;


    if (FALSE == handle_only_null)
    {
            /*[A]: If null xconn is used for scan, stop it*/

               /*If step scan/eitsc scan using this tuner are in progress, end them*/
            if ((StepScan_IsSearching() == TRUE) &&
                (pcc->xconnection == GetXconnectionFromStepScanObj()))
            {
                /*When aborting the scan, if the frontend on which the  scan is done is different
                from the default frontend (used in APIManualTune), the null xconn will be destroyed
                and re-created on the default frontend. If not, we need to destroy it here. */
                is_hybrid_scan = StepScan_IsHybridScan();
                ret_status = StepScan_ActionAbortSearch(&dummy_pl);

            }
#ifdef EITSC_SCAN_SUPPORT
            else if ((EitscScan_IsRunning() == TRUE) &&
                    (pcc->xconnection == EitscScan_GetXConnection()))
            {
                payload_eitscan.eitsc_scan_code = EITSC_SCAN_ERR_STOPPED_BY_CORE;
                ret_status = EitscScan_ActionStopScan(&payload_eitscan);

            }
#endif
            else
            {
                /*There is no scan on the null consumer, so set TRUE to destroy it.*/
                handle_only_null = TRUE;
            }

        }


    /*[B]: Destroy xconnection and try to create it using another tuner*/
    if ((TRUE == handle_only_null) ||
        (OK != ret_status) ||
        (FALSE == is_hybrid_scan))
    {
        ret_status = XCDestroyNullConsumer();
        ret_status |= XCCheckNullConsumer(&ref_xconn);
    }

    return (ret_status);
}


/*******************************************************************************
 *
 *  Function Name : XCDestroyNullConsumer
 *  Description   : Destroys NULL consumer
 *
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       : OK if NULL consumer is present and destroyed the same
 *                : This function only tells DBMAN about NULL consumer
 *                  destruction
 *
 ******************************************************************************/

STATUS XCDestroyNullConsumer()
{
    STATUS status = NOT_OK;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    CORE_CONNECTION *pnc = NULL;
    XCONNTYPE   xconn_type = XCONNTYPE_INVALID;
#ifdef ENABLE_SATCR_SUPPORT
    SATCR_PL_XCONNECTION_DESTROYED satcr_xconn_info = {XCONNECTION_INVALID};
    SATCR_PL_SYNC_RETURN satcr_ret_pl;
    ULONG ret_ev = 0;
#endif /* ENABLE_SATCR_SUPPORT */

    status = XCGetXconnByType(&xconnection, XCONNTYPE_NULL_CONSUMER);

    if ((status == OK ) && (XCGetCoreConnection(xconnection, &pnc) == OK))
    {
        status = XCSendDestroyEvToDBM(xconnection);

        if(OK == status)
        {
#ifdef ENABLE_SATCR_SUPPORT
            if ((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())
                || (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
            {
                /* Once the xconn is destroyed, this event gets posted to SATCR task to
                 * clear the timers associated with the xconn; This is done to avoid the
                 * retry timers being posted to SATCR task and retrying after the timer
                 * gets elapsed, although the  xconn is actually destroyed. */
                satcr_xconn_info.xconnection = xconnection;

                if (OSQEasyPostSyncTimeout(&satcr_xconn_info,
                                           sizeof(satcr_xconn_info),
                                           SATCR_EV_QUEUE,
                                           SVM_TASK,
                                           SATCR_TASK,
                                           SATCR_EV_XCONNECTION_DESTROYED,
                                           &ret_ev,
                                           &satcr_ret_pl,
                                           sizeof(satcr_ret_pl),
                                           OS_NO_TIMEOUT) != OK)
                {
                    status = NOT_OK;
                }
            }
#endif /* ENABLE_SATCR_SUPPORT */

            if(OK == status)
            {
#ifdef VG_SESSION_SUPPORT
                VGSS_CloseVGSession(pnc);
#endif /* VG_SESSION_SUPPORT */
                /* store the xconn_type to pass it to MHC */
                xconn_type = pnc->conn_type;
                (void)XCStopXconnection(pnc, pnc->state);
                (void)XCDestroyXConnection(pnc);
#ifdef ENABLE_MHC_SUPPORT
                MHC_CONN_Notify_ServiceChange(xconnection,NOT_OK, xconn_type);
#endif

#ifdef ENABLE_MHSI_SUPPORT
                /*
                 * Media conenction is updated to MHSI only after posting event to DBMAN
                 * that the current xconnection destroyed. This is intentional because when
                 * MHC goes and cancels the section, DBMAN will no need to take any action.
                 * As DBMAN anyway has to cancel all the sections, so, we are handling after
                 * posting to DBMAN.
                 */
                SVM_MHSI_UpdateCommonXConnection(XCGetXConnectionGlobalSiTables(xconnection));
#endif
#ifdef ENABLE_MHC_SDLM_CLIENT
                SVM_SDLM_UpdateCommonXConnection(XCGetXConnectionGlobalSiTables(xconnection));
#endif

#ifdef ENABLE_ENC_SUPPORT
        SVM_ENC_UpdateCommonXConnection(XCGetXConnectionGlobalSiTables(xconnection));
#endif

#ifdef ENABLE_FEATURE_IBSI_RMD
        SVM_RMD_UpdateCommonXConnection(XCGetXConnectionGlobalSiTables(xconnection));
#endif
#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
        SVM_IpcSwDld_ConnectionUpdate(xconnection,NULL_DESTROYED,UPDATE_REASON_NONE);
#endif
            }
        }
        else
        {
            status = NOT_OK;
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDestroyNullConsumer",
                              "status = %d", status));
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
 *  Function Name : CheckAndActOnExistingXconnState
 *  Description   : Checking the status of existing xconn state and post pending
 *                       event if it is in PENDING or ALLOCATED state
 *
 *  Parameters    : XCONNECTION existing_xconn IN
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

void CheckAndActOnExistingXconnState(XCONNECTION existing_xconn)
{
    /* Temporary variable */
    USHORT Index = 0;
    /* Return variable to store the state of xconnection*/
    XC_STATE_MACHINE xconn_state = XC_AVAILABLE;

    /* CQ 646646 : AstroDMT_DVRLite,  Black screen Issues on SATCR,
       recording conflict and quater video. */

    /* If existing xconnection is in pending or allocated state,it means SVM task
       processed SVM_EV_CREATE_XCONNECTION and it is not yet processed
       SVM_EV_CHECK_PENDING_XCONNECTIONS of existing xconn, So before processing pending
       event for the existing xconnection, if we try to post SVM_EV_CREATE_XCONNECTION for
       the new xconn, it is returning resources unavailable error and got blank screen.
       FIX - So before posting create xconnection event for new xconn,we will check the
       state of existing xconn, if it is in PENDING or ALLOCATED state, we will post the
       SVM_EV_CHECK_PENDING_XCONNECTIONS for the existing xconn event
       before posting SVM_EV_CREATE_XCONNECTION event for the new xconn */

    XCGetLock();

    /* Get the state of existing xconn */

    if (existing_xconn != XCONNECTION_INVALID)
    {
        for (Index = 0; Index < MAX_XCONNECTIONS; Index++)
        {
            if (xc_core_connections[Index].xconnection == existing_xconn)
            {
                 /* Found the xconnection */
                 xconn_state = xc_core_connections[Index].state;
                 break;
            }
        }
    }

    XCFreeLock();

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndActOnExistingXconnState",
    "CCA The state of existing xconnection %d is : %d ", existing_xconn , xconn_state));

    if((XC_PENDING == xconn_state) || (XC_ALLOCATED == xconn_state))
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndActOnExistingXconnState",
        "CCA Existing xconn is in pending or allocated state"));

        /* Existing xconn is still in pending state or allocated state, so post
           pending event for the existing xconn before posting create xconn event for
           new xconn */

        if (OSQEasyPost(NULL ,0,SVM_EV_QUEUE, PSC_TASK,
               SVM_TASK, SVM_EV_CHECK_PENDING_XCONNECTIONS) == OK)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndActOnExistingXconnState",
            "CCA Pending XConn Event is being sent successfully "));
        }
    }

}

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
/*******************************************************************************
 *
 *  Function Name : CheckIfDelayConfigDueToPendingXcon
 *  Description   : Check if Configure of given 'pcc' needs to be delayed due to
 *                  dependency on an existing PENDING XCONN to move out of
 *                  PENDING state.
 *
 *  Parameters    : CORE_CONNECTION*
 *  Changes       :
 *  Returns       : XCONNECTION_INVALID if Configure can proceed,
 *                  else some valid PENDING XCONNECTION if Configure should be
 *                  delayed until that XCONN is CONFIGURED or DESTROYED.
 *
 ******************************************************************************/
static XCONNECTION CheckIfDelayConfigDueToPendingXcon(const CORE_CONNECTION* const pcc)
{
    XCONNECTION pending_xconn_delaying_config = XCONNECTION_INVALID;

    /* When SCD enabled, existing share xconnection could be in PENDING state
     * waiting for SCD XCON to free the TUNER. But sharing logic fails new XCON
     * if resources for existing_xconnection not yet allocated (CONFIGURED).
     * To avoid this causing failure, we delay new XCONN Config */
    if (IsXconnPending(pcc->existing_xconnection))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                        "CheckIfDelayConfigDueToPendingXcon",
                        "Existing shared XCON %u PENDING so XCON %u Config delayed!",
                        pcc->existing_xconnection, pcc->xconnection));
        pending_xconn_delaying_config = pcc->existing_xconnection;
    }
    else
    {
        /* When SCD enabled, previous LIVE XCON could be in PENDING state waiting
         * for SCD XCON to free TUNER. Since CORE assumes only one LIVE can be
         * PENDING (see XCCheckIfPendingXConnIsAllowed), new LIVE XCON Config
         * will fail. To avoid this, we delay new XCONN Config until previous
         * PENDING LIVE XCON gets Configured or Destroyed */
        if (pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
        {
            pending_xconn_delaying_config = CheckAndGetPrevPendingLiveXcon(pcc);
            if (XCONNECTION_INVALID != pending_xconn_delaying_config)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                        "CheckIfDelayConfigDueToPendingXcon",
                        "Another XCON %u to same dest PENDING so XCON %u (share %u) Config delayed!",
                        pending_xconn_delaying_config, pcc->xconnection,
                        pcc->existing_xconnection));
            }
        }
    }

    return pending_xconn_delaying_config;
}

/*******************************************************************************
 *
 *  Function Name : CheckAndGetPrevPendingLiveXcon
 *  Description   : Check if there is another LIVE XCONN in PENDING state to the
 *                  same destination as given 'pcc' and if yes, return it.
 *
 *  Parameters    : CORE_CONNECTION*
 *  Changes       :
 *  Returns       : valid PENDING XCONNECTION if found else XCONNECTION_INVALID
 *
 ******************************************************************************/
static XCONNECTION CheckAndGetPrevPendingLiveXcon(const CORE_CONNECTION* const pcc)
{
    SVM_XCON_LIST_ITERATOR xcon_iter = {0};
    const CORE_CONNECTION* other_pcc = NULL;
    XBOOL is_same_dest = XFALSE;
    XCONNECTION pending_xconn = XCONNECTION_INVALID;

    (void)XCGetLock();

    XCListGetIterator(&xcon_iter);

    other_pcc = XCListIteratorGetNext(&xcon_iter);
    while (other_pcc != NULL)
    {
        /* If another LIVE XCON to same destination is PENDING */
        if ((other_pcc != pcc) &&
            (other_pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
            (other_pcc->state == XC_PENDING) &&
            (XMW_LOCATOR_IsSame(&pcc->dest_cfg,
                                &other_pcc->dest_cfg,
                                &is_same_dest) == XSTATUS_OK) &&
                        (is_same_dest == XTRUE))
        {
            pending_xconn = other_pcc->xconnection;
            break;
        }

        other_pcc = XCListIteratorGetNext(&xcon_iter);
    }

    (void)XCFreeLock();

    return pending_xconn;
}

/*******************************************************************************
 *
 *  Function Name : ResumeXconsWaitingOnGivenXcon
 *  Description   : Resumes any XCON which is waiting for the given 'xconnection'
 *                  to move out of PENDING state.
 *                  To be called when an XCONN moves out of PENDING state to
 *                  either CONFIGURED or DESTROYED state.
 *
 *  Parameters    : XCONNECTION - given xconn which has moved out of PENDING state
 *                  is_xconn_destroyed - is given xconn destroyed or configured
 *
 *  Changes       : Resumes other XCONs waiting on given 'xconnection'
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ResumeXconsWaitingOnGivenXcon(XCONNECTION xconnection,
                                          BOOLEAN is_xconn_destroyed)
{
    USHORT idx = 0u;

    XCGetLock();

    for (idx = 0u; idx < MAX_XCONNECTIONS; idx++)
    {
        if ((xc_core_connections[idx].state == XC_ALLOCATED) &&
            (xc_core_connections[idx].xconn_delaying_config == xconnection))
        {
            SVM_PL_CREATE_XCONNECTION payload_config_xcon = {0};

            XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "ResumeXconsWaitingOnGivenXcon",
                    "Resuming Config XCON %u (share %u) as other XCON %u %s",
                    xc_core_connections[idx].xconnection,
                    xc_core_connections[idx].existing_xconnection,
                    xc_core_connections[idx].xconn_delaying_config,
                    (is_xconn_destroyed) ? "DESTROYED" : "CONFIGURED"));

            xc_core_connections[idx].xconn_delaying_config = XCONNECTION_INVALID;

            /* if XCONN we were waiting for is destroyed and existing_xconnection
               is set to same XCONN, then we Configure without SHARING */
            if (is_xconn_destroyed)
            {
                if (xc_core_connections[idx].existing_xconnection == xconnection)
                {
                    xc_core_connections[idx].existing_xconnection = XCONNECTION_INVALID;
                }
            }

            payload_config_xcon.xconnection = xc_core_connections[idx].xconnection;
            payload_config_xcon.resource_to_share = XRESOURCE_TYPE_TUNER;

            if (OSQEasyPost(&payload_config_xcon, sizeof(SVM_PL_CREATE_XCONNECTION),
                            SVM_EV_QUEUE, PSC_TASK, SVM_TASK,
                            SVM_EV_CREATE_XCONNECTION) != OK)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                "ResumeXconsWaitingOnGivenXcon",
                                "OSQEasyPost(SVM_EV_CREATE_XCONNECTION) FAILED"));
            }
        }
    }

    XCFreeLock();
}

/*******************************************************************************
 *
 *  Function Name : IsXconnPending
 *  Description   : Check if the given 'xconnection' is in PENDING state
 *
 *  Parameters    : XCONNECTION
 *  Changes       :
 *  Returns       : TRUE if given 'xconnection' is PENDING else FALSE
 *
 ******************************************************************************/
static BOOLEAN IsXconnPending(XCONNECTION xconnection)
{
    /* Temporary variable */
    USHORT idx = 0u;
    XC_STATE_MACHINE xconn_state = XC_AVAILABLE;

    XCGetLock();

    /* Get the state of existing xconn */
    if (xconnection != XCONNECTION_INVALID)
    {
        for (idx = 0; idx < MAX_XCONNECTIONS; idx++)
        {
            if (xc_core_connections[idx].xconnection == xconnection)
            {
                 /* Found the xconnection */
                 xconn_state = xc_core_connections[idx].state;
                 break;
            }
        }
    }

    XCFreeLock();

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IsXconnPending",
                      "CCA The state of xconnection %u is : %d",
                      xconnection , xconn_state));

    return (XC_PENDING == xconn_state);
}
#endif /* FEATURE_DAI_SCD || IRIS_DATA_FILTER_ON_SCD_XCONN */
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef STORE_EITPF_DURING_RECORD
/*******************************************************************************
 *
 *  Function Name : IsXconnValidForEitPfStore
 *  Description   : EIT-PF is valid to store only if xconnection is in running
 *                  or waiting ca state. if condition is TRUE, this function
 *                  returns TRUE, else FALSE.
 *
 *
 *  Parameters    : XCONNECTION
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
BOOLEAN IsXconnValidForEitPfStore( XCONNECTION xconnection )
{
    CORE_CONNECTION *pcc = NULL;
    BOOLEAN return_status = FALSE;

    if ( XCGetCoreConnection( xconnection, &pcc ) == OK )
    {
        /* New/Version update EITPF will be pushed to Hard Disk only when xconnection
           is in Running state or Recording is getting started */
        if ( XC_RUNNING == pcc->state )
        {
            return_status = TRUE;
        }
        else
        {
            XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "IsXconnValidForEitPfStore",
                               "Xconnection State:%d", ( pcc->state ) ));
        }
    }

    return ( return_status );
}
#endif


/******************************************************************************
 *
 *  Function Name : XCCheckFrontEndAndCreateNullConsumer
 *  Description   : Check if NULL consumer is created in some other frontend
 *                  earlier, if its not created creates the same in the
 *                  frontend and delivery parameter provided as input.
 *
 *  Parameters    : DELIVERY_DESC * - delivery to which null consumer has to be
 *                              created if its not created earlier.
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK - on creating NULL consumer
 *                  NOT_OK - if NULL consumer couldnt be created
 *
 *
 ******************************************************************************/
STATUS XCCheckFrontEndAndCreateNullConsumer(DELIVERY_DESC *new_descriptor)
{
    STATUS ret_status = NOT_OK;
    XCONNECTION ref_xconnection = XCONNECTION_INVALID;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY,
                      INS_FILE_LINE,
                      "XCCheckFrontEndAndCreateNullConsumer",
                      "Entering.."));
    if(NULL != new_descriptor)
    {
        /*Check if null was created on some other frontend before*/
        /*If its not created copy the null consumer descriptor and
            create the null consumer now*/
        if((DESCRIPTOR_TAGS)null_consumer_descriptor.tag == DT_RESERVED_0)
        {
            memcpy((void *)&null_consumer_descriptor,
                   (void *)new_descriptor,
                    sizeof(DELIVERY_DESC));
#ifdef SNTPC_USED
            /*Check and create the null consumer. We can also call Action*/

            CheckAndStartTimeClient();
#endif

            (void)XCCheckNullConsumer(&ref_xconnection);
        }
        ret_status = OK;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_EXIT,
                      INS_FILE_LINE,
                      "XCCheckFrontEndAndCreateNullConsumer",
                      "Exiting ret_status = %d",
                       ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : XCCheckFrontEndAndCreateNullConsumerIPProd
 *  Description   : Check if NULL consumer is created in some other frontend
 *                       earlier, if its not created creates the same in the
 *                       frontend and delivery parameter provided as input.
 *                       If NULL consumer is successfully created then add CA Multicast address
 *                       as well to the IPFrontend
 *
 *  Parameters    : DELIVERY_DESC * - delivery to which null consumer has to be
 *                              created if its not created earlier.
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK - on creating NULL consumer
 *                  NOT_OK - if NULL consumer couldnt be created
 *
 *
 ******************************************************************************/
/*Check the Macro*/
#ifdef IP_CMDC_SI_CLIENT
STATUS XCCheckFrontEndAndCreateNullConsumerIPProd(DELIVERY_DESC *delivery_desc)
{
    XCONNECTION ref_xconnection = XCONNECTION_INVALID;
    STATUS ret_status = OK;


    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY,
              INS_FILE_LINE,
              "XCCheckFrontEndAndCreateNullConsumerIPProd",
              "Entering.."));
    if (delivery_desc != NULL)
    {
        /* Check if null was created on some other frontend before
        * If its not created copy the null consumer descriptor and
        * create the null consumer now*/
        if (( (UBYTE)DT_RESERVED_0 == null_consumer_descriptor.tag) && (StepScan_IsSearching() != TRUE))
        {
            memcpy((void *)&null_consumer_descriptor,
                (void*)delivery_desc,
                sizeof(DELIVERY_DESC));

            ret_status = XCCheckNullConsumer(&ref_xconnection);
            /*Add EMM Multicast Address to the IP FrontEnd if NULL consumer is successfully created*/

            if (OK == ret_status)
            {
                ret_status = AddEMMMulticastAddress(ref_xconnection);
            }
        }
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : AddEMMMulticastAddress
 *  Description   : Checks if EMM Multicast address is present in provisional manager and triggers
 *               further processing of the EMM Multicast address
 *  Parameters    : XCONNECTION ref_xconn
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK - on adding EMM Multicast address to xconnection
 *                  NOT_OK - if EMM Multicast address could not be added
 *
 *
 ******************************************************************************/
static STATUS AddEMMMulticastAddress(XCONNECTION ref_xconn)
{
    STATUS ret_status = NOT_OK;
    PRIV_PROV_EMM_STREAM_INFO priv_emm_info = {0};
    IP_ADDRESS_INFO emm_group_info[CA_IP_ADDRESS_LIST_LENGTH] = {{0}};

    priv_emm_info.emm_group_info = emm_group_info;
    priv_emm_info.size = CA_IP_ADDRESS_LIST_LENGTH;
    priv_emm_info.index = 0;
    PopulateCasID(&priv_emm_info);

    if (NOT_OK == GetProvisionInformation(PRIV_CA_IP_GROUP_TAG_INFO, (void*)&priv_emm_info, TRUE))
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCCheckFrontEndAndCreateNullConsumerIPProd","GetProvisionInformation returns NOT OK"));
    }
    else
    {
     ret_status = ProcessPrivEMMInfo(&priv_emm_info, ref_xconn);
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : ProcessPrivEMMInfo
 *  Description   : Checks if EMM Multicast address is present and adds to the xconnection
 *  Parameters    : PRIV_PROV_EMM_STREAM_INFO *priv_emm_info, XCONNECTION ref_xconn
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK - If Address is added to the xconnection
 *                  NOT_OK - If No Address is passed to this fucntion
 *
 ******************************************************************************/
static STATUS ProcessPrivEMMInfo(PRIV_PROV_EMM_STREAM_INFO *priv_emm_info, XCONNECTION ref_xconn)
{
    IP_STREAM_INFORMATION ip_stream_info = {0};
    STATUS ret_status = NOT_OK;
    UBYTE count = 0;

    if (0 == priv_emm_info->size)
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCCheckFrontEndAndCreateNullConsumerIPProd","NO CA Address to be added"));
    }
    else
    {
        for(count = 0; count < priv_emm_info->size; count++)
        {
            ip_stream_info.stream_type = IP_STREAM_TYPE_CA_DATA;
            ip_stream_info.ip_desc.address_mask = IP_ADDRESS_DST;
            memcpy((void *)&(ip_stream_info.ip_desc.dest_ip_info), (void *)&(priv_emm_info->emm_group_info[count]), sizeof(IP_ADDRESS_INFO));

            AddStreamToXconnection(ref_xconn, &ip_stream_info, TRUE);
        }
        ret_status = OK;
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : PopulateCasID
 *  Description   : Populates CAS ID
 *  Parameters    : PRIV_PROV_EMM_STREAM_INFO *priv_emm_info
 *
 *  Changes       : NONE.
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void PopulateCasID(PRIV_PROV_EMM_STREAM_INFO *priv_emm_info)
{
    CA_ATTRIBUTE ca_attr={0};
    if( NULL == CA_GetAttribute(CA_CA_SYSTEM_ID, &ca_attr))
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE," XCCheckFrontEndAndCreateNullConsumerIPProd","Error NOT able to get system ID \n"));
        priv_emm_info->cas_id = 0;
    }
    else
    {
        priv_emm_info->cas_id = ca_attr.ca_system_id;
    }
}

#endif

/******************************************************************************
 *
 *  Function Name : XCNotifyNullConsumerStatus
 *  Description   : notifies the null consumer status to application if the null
 *                  consumer has been created for CMDC.
 *
 *  Parameters    : NONE.
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK - if event is sent successfully
 *                  NOT_OK - if NULL consumer is not created for the cmdc
 *                      fronted
 *
 *
 ******************************************************************************/

STATUS XCNotifyNullConsumerStatus(void)
{
    STATUS ret_status = NOT_OK;

    PL_SERVICE_STATUS pl_status;

    memset(&pl_status,0,sizeof(PL_SERVICE_STATUS));

    XCGetLock();
    if((null_consumer_descriptor.tag == (UBYTE)DT_IP_DELIVERY_SYSTEM)&&
       ((null_consumer_descriptor.network.ip.stream_type == IP_STREAM_TYPE_CMDC_DATA) ||
         (null_consumer_descriptor.network.ip.stream_type == IP_STREAM_TYPE_SI_DATA)) )
    {
        pl_status.status = SS_NO_SERVICE_SELECTED;
        pl_status.xconnection = (XCONNECTION)NULL_CONSUMER_XCONNECTION;

        if (null_consumer_descriptor.network.ip.stream_type == IP_STREAM_TYPE_CMDC_DATA)
        {
            /*ULive01143472 :- CLONE of 1137585: [viasat_OTT_830_1.0.28_mnt][PTM]Video goes
            blank on exiting pdl play back in IP mode*/
            null_consumer_descriptor.tag = (UBYTE)DT_RESERVED_0;
        }
        /*we dont need other elements in the payload. hence not setting the same.*/

    XCFreeLock();

    ret_status = XCSendEventFromProducer((XCONNECTION)NULL_CONSUMER_XCONNECTION,
                                             &pl_status,
                                             sizeof(PL_SERVICE_STATUS),
                                             APP_EV_QUEUE,
                                             SVM_TASK,
                                             APP_TASK,
                                             EV_SERVICE_STATUS,
                                             SVM_API_WAIT_TICKS,
                                             SVM_API_TRY_TIMES);
    }
    else
    {
        XCFreeLock();
    }

    return ret_status;

}
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
/******************************************************************************
 *
 *  Function Name : XCGetDefaultContextPcc
 *
 *  Description   : Returns the core connection structure corresponding to the default context.
 *
 *
 *  Parameters    : CORE_CONNECTION**: output pointer to the structure.
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK - if the output pointer has been set properly
 *                      NOT_OK - if output pointer is NULL or we are unable to find default context's
 *                                      core conection.
 *
 ******************************************************************************/
STATUS XCGetDefaultContextPcc(CORE_CONNECTION **pccon)
{
    STATUS                 status = NOT_OK;
    CONTEXT             *pContext = NULL;

    if(pccon != NULL)
    {
        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
        CONTEXT_GetDefaultContext(&pContext);
        if(pContext != NULL)
        {
            if (OK == XCGetCoreConnection(pContext->xconn, pccon))
            {
                status = OK;
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"XCGetDefaultContextPcc","XCGetCoreConnection failed for xconn:%d context_id:%d",pContext->xconn,pContext->context_id));
            }
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"XCGetDefaultContextPcc","CONTEXT_GetDefaultContext returned NULL"));
        }
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : XCGetDecoderByXconn
 *
 *  Description   : Returns the decoder used by the correcponding xconn
 *
 *  Parameters    : XCONNECTION: xconnection number
 *                  DEVICE_NO: decoder number
 *  Changes       : NONE.
 *
 *  Returns       : OK - if the decoder number is found corresponding to xconnection passed
 *                  NOT_OK - if the decoder number is not found corresponding to
 *                  xconnection passed
 *
 ******************************************************************************/

STATUS XCGetDecoderByXconn(XCONNECTION xconnection, DEVICE_NO *decoder_no)
{
    UBYTE i;
    STATUS status = NOT_OK;

    for(i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].xconnection== xconnection)
             && (xc_core_connections[i].state > XC_PENDING)
             && (xc_core_connections[i].pcons->cons_device.dev_type == DEVICE_TYPE_DECODER))
        {
            *decoder_no = xc_core_connections[i].pcons->cons_device.dev_no;
            status = OK;
            break;
        }

    }

    return status;
}
#ifdef ENABLE_USB_FRONTEND_SUPPORT
/*******************************************************************************
 *
 *  Function Name : XCGetProducerConnectivity
 *  Description   : This function returns the state of the frontend :
 *
 *  Parameters    : IN: const XLOCATOR *src_cfg
 *                         IN: DEVICE_NO device
 *                         IN :PRODUCER_DEV_TYPE device_type
 *  Changes       :
 *  Returns       : For internal tuner and file producers it returns PROD_DEV_INT
 *                  For external tuner prducers it returns PROD_DEV_CONNECTED or
 *                  PROD_DEV_DISCONNECTED.
 *
 *
 ******************************************************************************/
static PROD_DEVICE_STATE XCGetProducerConnectivity(const XLOCATOR *src_cfg,
                                           DEVICE_NO device,
                                           PRODUCER_DEV_TYPE device_type)
{
    PROD_DEVICE_STATE connectivity = PROD_DEV_NOT_USED;

    switch(src_cfg->type.event.tag & 0xF0)
    {
        case XLOCATOR_TYPE_EVENT_DVB_SI:
        {
            (void)RESGetProducerDeviceState(device, device_type, &connectivity);
        }
        break;
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
        case XLOCATOR_TYPE_IP_PROGRAM:
#else
        case XLOCATOR_TYPE_IP_VOD:
#endif
         case XLOCATOR_TYPE_FILE:

            connectivity = PROD_DEV_INT; /*For playback, the producer device i.e file is always internal*/
         break;

         default:
         break;
    }

    return (connectivity);

}

/*******************************************************************************
 *
 *  Function Name : ActionExternalFrontEndUpdate
 *
 *  Description   : This function takes all the action required when an external
 *                      has been attached or detached.
 *                      a] It updates the front end array with the tuner information
 *                      b] It updates the connectivity array for all external tuners
 *                          [this is done only one time]
 *                      c] Handle xconnections on the tuner on the tuner
 *  Parameters    : void * payload : payload containing tuner information
 *
 *  Returns       : none
 *
 ******************************************************************************/
STATUS ActionExternalFrontEndUpdate(void *payload)
{

    STATUS status = OK;
    static BOOLEAN update_demux_link = TRUE;
    UBYTE i =0 ;
    SVM_PL_EXTERNAL_FRONTEND_UPDATE *pld = (SVM_PL_EXTERNAL_FRONTEND_UPDATE *)payload;
    ULONG num_demuxes = (ULONG)XCGetNumberOfDemuxes();
    CORE_DEVICE_TYPE  core_dev_type;
    ULONG sub_dev_type;

    /*Update connectivity array with the external tuner information only on the first pnp
     notification. It is done here because the demux capabilites may be sent before the
     internal frontend information in which case it would not be possible to make up the
     connectivity array for the external tuners.
     When pnp notification is received for an external tuner (on either cold boot or hot-plug)
     we can be sure that by this time the demux capabilities and the internal tuner info
     are already set to core by drivers. Therefore the connectivity array is updated for
     ALL external tuners once.*/
    if (update_demux_link)
    {
        update_demux_link = FALSE;
        UpdateDemuxLink();
    }
    if(OK == RESGetDeviceTypeAndSubType(pld->tuner_type, &core_dev_type, &sub_dev_type))
    {
        UpdateRFArray(pld, sub_dev_type);
    }
    switch (pld->event)
    {
        case DEVICE_EVENT_PLUGGED:
        {
            XCHandleExternalFrontendAttachment(pld->tuner_type, pld->tuner_no);
        }
        break;

        case DEVICE_EVENT_UNPLUGGED:
        {
            XCHandleExternalFrontendDetachment(pld->tuner_type, pld->tuner_no);
        }
        break;

        default:
        break;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCHandleExternalFrontendAttachment
 *
 *  Description   : This function handles all the xconnection on a tuner that has been reattached.
 *                      It gets the list of all xconnections on the tuner and resumes them by
 *                      re-activating the frontend, demux and requesting tuner lock.
 *                      It also checks if there are any pending xconnections that may require this
 *                      this tuner and establishes them.
 *
 *                      [Note]: if a tuning monitoring xconn was using the tuner before detachment,
 *                      we will not try to re-create it to keep consistency between behaviour for
 *                      tuning monitoring and null xconn that is used for for signal strength monitoring.
 *                      In the latter, we are destroying the xconnection completely.
 *
 *  Parameters    :   IN :PRODUCER_DEV_TYPE prod_type
 *                          IN :UBYTE tuner_no
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void XCHandleExternalFrontendAttachment(PRODUCER_DEV_TYPE prod_type,UBYTE tuner_no)
{
    UBYTE num_xconn = 0;
    XCONNECTION xconn_list[MAX_XCONN_SHARING_PRODUCER]; /*a tuner can be used in live,rec and tuning monitoring*/

    CORE_CONNECTION *pcc;
    UBYTE i = 0;
    STATUS status = OK;
    BOOLEAN tune_frontend = TRUE;


    /*For every xconnection that uses the tuner, establish it*/
    status = XCGetFrontendXconnList(prod_type,tuner_no,&num_xconn,xconn_list);

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCHandleExternalFrontendAttachment",
            "Number of xconnections on tuner id %d is %d ",tuner_no,num_xconn ));

    for (i = 0; i < num_xconn ; i++)
    {
        if (XCGetCoreConnection(xconn_list[i], &pcc) == OK)
        {
            if(pcc->state > XC_PENDING)
            {
                /*Resume the xconnection*/
                status = XCResumeXConnection(pcc , tune_frontend);

                tune_frontend = FALSE;
                if (status == NOT_OK)
                {
                    XCFreeXConnResources(pcc);
                    XCHandleXconnDestroyed(pcc);
                    XCGetLock();
                    pcc->state = XC_AVAILABLE;
                    XCFreeLock();
                }
            }
        }
    }

    /* Check pending xconnections only if there is atleast one xconn or
       you may end up creating null xconn on bootup here with tuner coldplug
    */
    if ( (num_xconn)  || (OK == XCCheckXconnPendingOnUSBFrontEnd(prod_type) ) )
    {
        /*Check pending xconnection because an xconn may have gone to pending state
          due to non-availability of this tuner*/
        if (OSQEasyPost(NULL ,0,SVM_EV_QUEUE, SVM_TASK,
                   SVM_TASK, SVM_EV_CHECK_PENDING_XCONNECTIONS) == OK)
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCHandleExternalFrontendAttachment",
            "CCA Pending XConn Event is being sent successfully "));
        }
    }
}

/*******************************************************************************
 *
*  Function Name : XCCheckXconnPendingOnUSBFrontEnd
*  Description       : This function check if there is any x-connection pending of pluggable device
*                    :
*  Parameters        : IN: PRODUCER_DEV_TYPE prod_type
*  Returns           : OK/NOT_OK
*
******************************************************************************/
static STATUS XCCheckXconnPendingOnUSBFrontEnd (PRODUCER_DEV_TYPE prod_type)
{
    UBYTE loop_idx = 0;
    STATUS status  = NOT_OK;
    PRODUCER_DEV_TYPE device_type = PDT_UNSPECIFIED;

    for( loop_idx = 0; loop_idx < MAX_XCONNECTIONS; loop_idx++ )
    {
       if ((xc_core_connections[loop_idx].pprod        == NULL) &&
            (xc_core_connections[loop_idx].state         == XC_PENDING) &&
            ((xc_core_connections[loop_idx].conn_type == XCONNTYPE_LIVE_VIEWING) ||
             (xc_core_connections[loop_idx].conn_type == XCONNTYPE_SCHEDULED_RECORD))  &&
             (OK == XCGetDeviceTypeFromXLocator(&xc_core_connections[loop_idx].src_cfg, &device_type))
          )
       {
           if (device_type == prod_type)
           {
                status = OK;
                break;
           }
       }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCHandleExternalFrontendDetachment
 *
 *  Description   : This fuction handles all the xconnections on the detached tuner.
 *                      a] Live/record are suspended, i.e DBM is informed to stop table collection.
 *                          If tuning monitoring is done on the xconn, it is stopped.
 *                      b] Null xconnection is destroyed and will be re-created on an available
 *                          tuner if possible.
 *                      c] Tuning monitoring xconn : only the timer is cleared. So that driver
 *                          calls for signal levels are not made for the detached tuner. Destruction
 *                          of this xconnection should be done by app.
 *
 *  Parameters    : IN: PRODUCER_DEV_TYPE prod_type
 *                          IN :UBYTE tuner_no
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void XCHandleExternalFrontendDetachment(PRODUCER_DEV_TYPE prod_type,UBYTE tuner_no)
{
    UBYTE num_xconn = 0;
    XCONNECTION xconn_list[MAX_XCONN_SHARING_PRODUCER]; /*a tuner can be used in live,rec and tuning monitoring*/
    DBM_PL_NEW_TS_STATUS new_ts_status = {0};

    CORE_CONNECTION *pcc;
    UBYTE i = 0;
    STATUS status = OK;
    STATUS ret_status;
    XCONNECTION xconnection;
    XC_FRONTEND_PRODUCER *pprod;

    /*For every xconnection that used the tuner, take action on the xconnection state*/
    status = XCGetFrontendXconnList(prod_type,tuner_no,&num_xconn,xconn_list);

    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCHandleExternalFrontendDetachment",
            "Number of xconnections on tuner id %d is %d status=%d",tuner_no,num_xconn,status ));


    for (i = 0; i < num_xconn ; i++)
    {
        xconnection = xconn_list[i];
        if (XCGetCoreConnection(xconnection, &pcc) == OK)
        {
            do
            {
                if(pcc->state == XC_PENDING)
                {
                    /* The xconn would have been pending on a consumer. Disassociate the producer from the xconn.
                        So that the xcon can now pend on producer also and possibly get another one.*/

                    XCGetLock();
                    pcc->pprod = NULL;
                    XCFreeLock();

                    break;
                }

                /************LIVE/RECORD/LIVE_PAUSE************/
                if((XCONNTYPE_LIVE_VIEWING == pcc->conn_type)
                || (XCONNTYPE_SCHEDULED_RECORD == pcc->conn_type)
                || (XCONNTYPE_LIVE_PAUSE_RECORD == pcc->conn_type))
                {
                    /*[A]: Send Notifications to Engine & XTV*/
                    XCSendEventsOnFrontendDetach(pcc);

                    /*[B]: If the tuner is also using for tuning monitoring, then just stop the signal event timer*/
                    pprod = ((XC_FRONTEND_PRODUCER *)(pcc->pprod));
                    if (pprod->current_service.signal_quality_enabled == TRUE)
                    {
                        XCClearXConnectionTimer(pcc->xconnection);
                    }

                    /*[C]: Tell DBM to stop collecting tables*/
                    new_ts_status.ts_status = TRANSPORT_STREAM_TUNER_LOST;
                    new_ts_status.xconnection = pcc->xconnection;

                    ret_status=  OSQEasyPost(&new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
                        DBM_EV_QUEUE, SVM_TASK, DBM_TASK, DBM_EV_NEW_TS_STATUS) ;
                    if (ret_status != OK)
                    {
                        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCHandleExternalFrontendDetachment",
                        "Posting to DBM failed :status =0x%x",ret_status));
                    }


                    /*[D]: Stop the xconnection , Unroute the demux and Deactivate the frontend*/
                    XCStopXconnection(pcc, pcc->state);

                    if (pcc->pcons->cons_device.dev_type == DEVICE_TYPE_DECODER)
                    {
                        SubtFilterEnd();
                        LsdDecoderEnd();
                    }


                    break;

                }

                /************ NULL CONSUMER ************/
                if (XCONNTYPE_NULL_CONSUMER == pcc->conn_type)
                {
                   XCHandleNullConsumerOnDisabledTuner(pcc,FALSE);
                   break;
                }

                /************ TUNING MONITORING ************/
                if (XCONNTYPE_TUNING_MONITORING == pcc->conn_type)
                {
                    /*just stop the signal event timer*/
                    pprod = ((XC_FRONTEND_PRODUCER *)(pcc->pprod));
                    if (pprod->current_service.signal_quality_enabled == TRUE)
                    {
                        XCClearXConnectionTimer(pcc->xconnection);
                    }
                    break;
                }
            }
            while (FALSE);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : XCSendEventsOnFrontendDetach
 *
 *  Description   : Sends events to Engine (only in case of Live) and XTV
 *                  about the xconnection on a detached tuner.
 *
 *  Parameters    : IN: CORE_CONNECTION *pcc
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void XCSendEventsOnFrontendDetach (CORE_CONNECTION *pcc)
{
    PL_SERVICE_STATUS app_payload;
#ifdef ENABLE_MHC_SUPPORT
     UBYTE client_index;
#endif

    /*For LIVE xconnection, post service status to Engine*/
    if ((XCONNTYPE_LIVE_VIEWING == pcc->conn_type))
    {
        app_payload.status = SS_TUNER_NON_EXISTENT;
        app_payload.service_ref.service_id = XCGetServiceId(pcc);
        app_payload.service_ref.transport_stream_id= ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.transport_stream_id;
        app_payload.service_ref.original_network_id= ((XC_FRONTEND_PRODUCER *)(pcc->pprod))->current_service.original_network_id;
        app_payload.xconnection = pcc->xconnection;

        OSQEasyPost(&app_payload, sizeof(PL_SERVICE_STATUS), APP_EV_QUEUE,
                    OSGetTaskID(), APP_TASK, EV_SERVICE_STATUS);
    }

    /*For LIVE/REC post warning to XTV depending on xconnection state*/
    if (pcc->state > XC_ESTABLISHED)
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_stopped)( pcc->xconnection, XCONN_STOP_RESULT_WARN_TUNER_DEVICE );
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_stopped)(pcc->xconnection, XCONN_STOP_RESULT_WARN_TUNER_DEVICE);
        }
#endif
    }
    else if (pcc->state == XC_CONFIGURED)
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)( pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNER_DEVICE );
            }
        }
#else
        if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNER_DEVICE);
        }
#endif
    }

}
#endif /* ENABLE_USB_FRONTEND_SUPPORT*/

/*CQ 1288043:Context implementation in CORE for Picture in Picture*/
/******************************************************************************
 *
 *  Function Name : CORE_GetDefaultContextXconn
 *
 *  Description   : Returns the xconn correcponding to default context
 *
 *  Parameters    : NONE
 *
 *  Changes       : NONE.
 *
 *  Returns       : XCONNECTION
 *
 ******************************************************************************/
XCONNECTION CORE_GetDefaultDecXconn(void)
{
    XCONNECTION xconn = XCONNECTION_INVALID;

    xconn = XCGetDecXconnection();
    return (xconn);
}

/*******************************************************************************
 *
 *  Function Name : AllocateResForTuningMonitoring
 *  Description   : Allocate Resources For Tuning Monitoring X-Connection.
 *  Parameters    : Input: cconnection, tuner_no, producer_dev_type
 *  Returns       : status (OK/NOT_OK)
 *
 ******************************************************************************/
static STATUS AllocateResForTuningMonitoring( XCONNECTION xconnection, DEVICE_NO tuner_no,
                                              PRODUCER_DEV_TYPE prod_dev_type )
{
    STATUS            status        = NOT_OK;
    BOOLEAN           configured    = FALSE;
    UBYTE             xconn_index   = 0;
    CORE_CONNECTION*  core_conn     = NULL;
    CORE_CONNECTION*  old_core_conn = NULL;
    CONSUMER_CLASS    *cons_class;
    PRODUCER_CLASS    *prod_class;

    /* Get Core Connection */
    if(XCGetCoreConnection(xconnection, &core_conn) == OK)
    {
        /* Check If X-Connection Allowed */
        if (XCCheckIfXConnIsAllowed(core_conn->conn_type)  == OK)
        {
            if(XCGetProducerAvailability(&core_conn->src_cfg, tuner_no, prod_dev_type) == RES_UNALLOCATED)
            {
                 /* Get Specified Prodcuer */
                XCGetProducer(&core_conn->src_cfg, tuner_no, prod_dev_type, core_conn, &configured, &old_core_conn);
                /*  Note: Since we are using null consumer the call of XCSubPendingConsumer in  XCAllocateDemuxConsumer won't be a problem */

                XCGetLock();
                core_conn->pprod->pcc[NOT_SHARED_INDEX]      = core_conn;
                 ((XC_PRODUCER *)core_conn->pprod)->selected_fe = prod_dev_type;
                XCFreeLock();

                /* Allocate Demux and Consumer */
                status = XCAllocateDemuxConsumer(core_conn);

                if ( (status == OK) ||
                 (status == PARAMETER_ERROR) ||
                 (status == HARDWARE_RESTRICTION) )
                {
                    status = OK;

                    /* Send event to DBM */
                    XCSendEventsOnCreation(core_conn);
                    /* We have to simulate the PMT arrival. It doesn't affect because a
                       null-consumer doesn't have to program PIDs of elementary streams, it
                       is used just for PSI-SI tables
                    */

                    if(OK == RESGetConsumerClass(core_conn->pcons->cons_device.dev_type, &cons_class))
                    {
                        cons_class->cons_notify_new_pmt(core_conn->pcons);
                        cons_class->xconn_run(core_conn->pcons);
                    }
/* Get index of this xconn */
                    if (XCGetSharedProducerIndex (core_conn, &xconn_index) == OK)
                    {
                        if(OK == RESGetProducerClass(core_conn->pprod->prod_device.dev_type, core_conn->pprod->prod_device.dev_sub_type, &prod_class))
                        {
                            prod_class->xconn_run(core_conn->pprod, xconn_index);
                        }

                    }

                    CLEAR_SERVICE_STATUS_MASK_BIT(core_conn->service_state.serv_status_mask, SERVICE_STATUS_MASK_PENDING_VALIDATION);

                }
                else if (NO_RESOURCE_AVAILABLE == status)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "AllocateResForTuningMonitoring",
                                      "DemuxConsumer resources not available"));
                    status = NOT_OK;
                    XCGetLock();
                    core_conn->pprod->pcc[NOT_SHARED_INDEX] = NULL;
                    core_conn->pprod                        = NULL;
                    XCFreeLock();
                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "AllocateResForTuningMonitoring",
                                      "XCAllocateDemuxConsumer returned unhandled status 0x%X",
                                      status));
                }
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "AllocateResForTuningMonitoring",
                                  "Requested tuner_no %u is in USE", tuner_no));
            }
        }
    }
    if(NOT_OK == status && core_conn != NULL)
    {
        XCGetLock();
        core_conn->state = XC_AVAILABLE;
        XCFreeLock();
    }
    return (status);
}

/******************************************************************************
 *
 *  Function Name : XCIsCaHoleJumpRequired
 *
 *  Description   : Returns whether CA hole jump is required on the xconn or not
 *
 *  Parameters    : xconnection - xconnection number
 *
 *  Changes       : NONE.
 *
 *  Returns       : TRUE when CA hole jump is required
 *                  FALSE on CA hole jump not required
 ******************************************************************************/
BOOLEAN XCIsCaHoleJumpRequired(XCONNECTION xconnection)
{
    BOOLEAN jump_needed = FALSE;
    int i;

    XCGetLock();
    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].xconnection ==  xconnection)
            && (xc_core_connections[i].state != XC_AVAILABLE)
            && (xc_core_connections[i].conn_type == XCONNTYPE_PLAYBACK))
        {
            jump_needed = TRUE;
        }
    }

    XCFreeLock();
    return jump_needed;
}

/******************************************************************************
 *
 *  Function Name : XCHandleXconnDestroyed
 *
 *  Description   : takes neccessary steps before the xconn being destroyed
 *
 *  Parameters    : pcc - core connection
 *
 *  Changes       : Clears the data structures, linked with the xconnection
 *
 *  Returns       : None
 *
 ******************************************************************************/
void XCHandleXconnDestroyed(CORE_CONNECTION *pcc)
{
    CONTEXT *pcontext;
    STATUS  status = OK;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if((f_dai_session_callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.xconn_type = XCONNTYPE_LIVE_VIEWING;
        f_dai_session_callback(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROYED, data);
    }
#endif

    /* BEGIN_IRIS_LIVE */
    /* PURPOSE: To handle XCONNECTION being destroyed */
#ifdef IRIS_LIVE
    XCON_IRIS_HandleDestroyed(pcc);
#endif
    /* END_IRIS_LIVE */

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCHandleXconnDestroyed", "xconn type %u xconn %u",
                pcc->conn_type,
                pcc->xconnection));

#ifdef MFN_SCAN
        /* call LocateSlotOfXconn() to free that xconn slot in global list array */
        MFN_DestroySlotOfXconnection(pcc->xconnection);
#endif


    switch (pcc->conn_type)
    {
        case XCONNTYPE_SCHEDULED_RECORD:
        {
            ClearRecXconnection(pcc->xconnection);
        }
            break;


#ifndef ENABLE_MEDIA_GATEWAY
#if defined (ENABLE_CONTENT_STREAMING) || defined (ENABLE_SYNC_AND_GO)
        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
        case XCONNTYPE_TRANSFER_TO_NETWORK:
        {
            status = CONTEXT_GetContextByXconnection(pcc->xconnection, &pcontext);
            if (status == OK)
            {
                SVM_RemovePlayToHttpClient(pcontext->player_context.param.streaming.client_id);

                CONTEXT_SetXconnection(pcontext->context_id,XCONNECTION_INVALID);
                CONTEXT_FreeContext(pcontext->context_id);
            }
        }
            break;
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */
#endif
#ifdef ENABLE_SYNC_AND_GO
        /*CQ 1938622:Transcoding doesn't resume after streaming is completed.*/
        case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
        {
            status = CONTEXT_GetContextByXconnection(pcc->xconnection, &pcontext);
            if (status == OK)
            {
                CONTEXT_SetXconnection(pcontext->context_id,XCONNECTION_INVALID);
            }
        }
            break;
#endif /* ENABLE_SYNC_AND_GO */

        case XCONNTYPE_LIVE_VIEWING:
        case XCONNTYPE_PLAYBACK:
        case XCONNTYPE_VOD_PLAYBACK:
        case XCONNTYPE_NETWORK_FILE_PLAYBACK:
        case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
#ifdef ENABLE_USBCAM_SUPPORT
        case XCONNTYPE_USBCAM_LIVE_VIEWING:
#endif
        {

            /* In case we dont get a PMT for a service whose advance overriden information was stored, we will
            explicitly reset the advance overriden information to default before destroying the xconnection. */

            ClearAdvanceOverrideLanguageInfo(CT_AUDIO,pcc->xconnection);  /* Reseting advance override information of audio */
            ClearAdvanceOverrideLanguageInfo(CT_SUBTITLES,pcc->xconnection);  /* Reseting advance override information of subtitle */


            /*Reset the xconnection in context store*/
            status = CONTEXT_GetContextByXconnection(pcc->xconnection, &pcontext);

            if (status == OK)
            {
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
                /*CQ2386806*/
                /*When tuning to a service requiring external tuner, with the tuner disconnected, the xconnection created remains in pending state on
                the producer and consumer even after the consumer held by the previous xconn has been released  (ref: XCAllocateProdDemuxCons).
                But the decoder matrix would have been set (ref: XCAllocateProdDemuxCons->XCGetConsumerAvailability). The decoder matrix should
                be reset when this pending xconnection is destroyed, otherwise the subsequent live xconnection will not get a consumer because
                XCAllocateProdDemuxCons->XCGetConsumerAvailability will always fail resulting in a black screen. Hence we are re-setting the
                decoder matrix here.
                */
                /*
                 * FEATURE_DAI_SCD - When Live xcon is in XC_PENDING state and waiting for SCD xcon to be released,
                 * if user initated another channel change at the same time, current xcon going from PENDING to
                 * DESTROYED leaves the DecoderMatrix in allocated state and so needs reset.
                 */
                if ((pcc->pcons == NULL)
                && (pcontext != NULL))
                {
                    XCResetDecoderMatrix(pcontext->decoder_context.audio_decoder_nr[0],
                                         pcontext->decoder_context.video_decoder_nr[0]);
                }
#endif /* defined (ENABLE_USB_FRONTEND_SUPPORT) || defined (FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN) */
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

                CONTEXT_SetXconnection(pcontext->context_id,XCONNECTION_INVALID);
            }
        }
            break;
#ifdef  ENABLE_MEDIA_GATEWAY
        case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
        case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
        case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
        case XCONNTYPE_PLAY_DRM_TO_NETWORK:
        {
            /*Reset the xconnection in context store*/
            ClearStreamingXconnection(pcc->xconnection);
        }
        break;
        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
        case XCONNTYPE_TRANSFER_TO_NETWORK:
        break;
#endif
        default:
            break;
    }

    if((pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
       (pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"XCHandleXconnDestroyed",
                        "@@PMON@@,trace,mediacon,mc-destroyed,%u,fsnfmt=,hMC=0x%x",
                        pcc->xconnection, pcc->xconnection));
    }
}

/******************************************************************************
 *
 *  Function Name : XCConfigureDrmLicense
 *
 *  Description   : Configure Drm license ID
 *
 *  Parameters    : pcc
 *
 *  Changes       : NONE.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS XCConfigureDrmLicense(CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCConfigureDrmLicense", "Entry"));

#ifdef ENABLE_DRM_ABR
    if(VGSS_IsDrmLicenseRequested(pcc->xconnection) == TRUE)
    {
        status = VGSS_ConfigureDrmLicenseId(pcc->xconnection);
    }
    else
#endif /* ENABLE_DRM_ABR */
    {
        /* For OTT CA/Clear Services, Set License ID as Null
               * If License ID is null, SHIM will treat it in OTT CA flow */
        status = XCSetNullLicenseId(pcc);
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCConfigureDrmLicense", "status=%d", status));
    return status;
}

/******************************************************************************
 *
 *  Function Name : XCSetNullLicenseId
 *
 *  Description   : Set NULL license ID for OTT CA/Clear Services
 *
 *  Parameters    : pcc
 *
 *  Changes       : NONE.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS XCSetNullLicenseId(CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;
#ifdef CDI
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;

    status = XCGetNwProducerSubType(pcc, &nw_prod_sub_type);
    if(status== OK)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCSetNullLicenseId", "nw_prod_sub_type=%d", nw_prod_sub_type));
        switch(nw_prod_sub_type)
        {
            case HTTP_ABR_PLAYBACK:
            case HTTP_ABR_VOD_PLAYBACK:
                    status = HDISHIM_SetXconnParam(pcc->xconnection, PARAM_DRM_LICENSE_IDENTIFIER, NULL);
            break;

            default:
            break;
        }
    }
#endif /* CDI */
    return status;
}

/******************************************************************************
 *
 *  Function Name : XCGetXconnFrontEndTypeByServiceRef
 *
 *  Description   : Gets the front end type associated with the current xconnection.
 *
 *  Parameters    : IN : SERVICE_REF *serv_ref : service reference
 *                  OUT: USHORT *front_end_type
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
STATUS XCGetXconnFrontEndTypeByServiceRef(const SERVICE_REF *service_ref, USHORT *front_end_type)
{
    STATUS status = NOT_OK;
    int slot = 0;
    SERVICE_REF xconn_srv_ref = {0};
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    SERVICE_REF shared_xconn_srv_ref = {0};
    CORE_CONNECTION *shared_xconn_pcc;
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

    XCGetLock();
    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if((XC_AVAILABLE != xc_core_connections[slot].state) && (NULL != xc_core_connections[slot].pprod))
        {
            GetCurrentServiceRef((xc_core_connections + slot), &xconn_srv_ref);

            if((service_ref->service_id == xconn_srv_ref.service_id) &&
               (service_ref->transport_stream_id == xconn_srv_ref.transport_stream_id) &&
               (service_ref->original_network_id == xconn_srv_ref.original_network_id))
            {
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
                if((XCONNECTION_INVALID != xc_core_connections[slot].existing_xconnection) && (OK == XCGetCoreConnection(xc_core_connections[slot].existing_xconnection, &shared_xconn_pcc)))
                {
                        GetCurrentServiceRef(shared_xconn_pcc, &shared_xconn_srv_ref);
                        if((service_ref->service_id == shared_xconn_srv_ref.service_id) &&
                           (service_ref->transport_stream_id == shared_xconn_srv_ref.transport_stream_id) &&
                           (service_ref->original_network_id == shared_xconn_srv_ref.original_network_id))
                        {
                            status = OK;
                            *front_end_type = (USHORT) shared_xconn_pcc->pprod->selected_fe;
                            break;
                        }
                        else
                        {
                            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetXconnFrontEndTypeByServiceRef",
                                "primary xconn is not on the same service ref[%d %d %d]",
                                shared_xconn_srv_ref.service_id, shared_xconn_srv_ref.transport_stream_id, shared_xconn_srv_ref.original_network_id));
                        }
                }
                else
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
            {
                *front_end_type = (USHORT) xc_core_connections[slot].pprod->selected_fe;
                status = OK;
                break;
            }
        }
    }
    }
    XCFreeLock();

    return status;
}

#ifdef FEATURE_GENIE_SUPPORT
/******************************************************************************
 *
 *  Function Name : XCGetXconnDetailsById
 *
 *  Description   : gets Xconn details of a given xconn id
 *
 *  Parameters    : IN : XCONNECTION xconn: Xconn id
 *                  OUT: XCONN_DETAILS *xconn_details : Xconn details
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
STATUS XCGetXconnDetailsById(XCONNECTION xconn, XCONN_DETAILS *xconn_details)
{
    STATUS status = NOT_OK;
    int slot = 0;

    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        /* Xconn information requested for the given xconn id */
        if(xconn == xc_core_connections[slot].xconnection)
        {
            status = OK;
            xconn_details->xconn          = xc_core_connections[slot].xconnection;
            xconn_details->xconn_type     = xc_core_connections[slot].conn_type;

            if(NULL != xc_core_connections[slot].pprod)
            {
                xconn_details->prod_dev_no        = xc_core_connections[slot].pprod->prod_device.dev_no;

                (void)ConvertCoreFrontEndTypeToApiType(
                    &xconn_details->prod_frontend_type,
                    xc_core_connections[slot].pprod->selected_fe);
            }

            if(NULL != xc_core_connections[slot].pdemux)
            {
                xconn_details->demux_dev_no        = xc_core_connections[slot].pdemux->demux_device.dev_no;
            }

            if(NULL != xc_core_connections[slot].pcons)
            {
                xconn_details->cons_dev_no         = xc_core_connections[slot].pcons->cons_device.dev_no;
            }
        }
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name : XCGetRecordXconnIdByServRef
 *
 *  Description   : gets Record Xconn Id of a given Service ref
 *
 *  Parameters    : IN : SERVICE_REF *serv_ref : service reference
 *                  OUT: XCONNECTION xconn: Xconn id
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
STATUS XCGetRecordXconnIdByServRef(SERVICE_REF *serv_ref, XCONNECTION *xconn)
{
    STATUS status = NOT_OK;
    UBYTE slot = 0;
    SERVICE_REF xconn_serv_ref;

    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if((XCONNTYPE_SCHEDULED_RECORD == xc_core_connections[slot].conn_type) &&
           (NULL != xc_core_connections[slot].pprod))
        {
            GetCurrentServiceRef(&xc_core_connections[slot],&xconn_serv_ref);
            if((xconn_serv_ref.service_id           == serv_ref->service_id) &&
               (xconn_serv_ref.transport_stream_id  == serv_ref->transport_stream_id) &&
               (xconn_serv_ref.original_network_id  == serv_ref->original_network_id))
            {
                *xconn = xc_core_connections[slot].xconnection;
                status = OK;
            }
        }
    }
    return status;
}
#endif /* FEATURE_GENIE_SUPPORT */

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
/******************************************************************************
 *
 *  Function Name : ActionReConfigResForExistingXcon
 *
 *  Description   : Reconfiguration of xconn with another front end
 *
 *  Parameters    : XCONNECTION xconnection; - xconn to be re-configured
 *                  XFRONTEND_TYPE frontend_type; - new front end type
 *                  UBYTE resource_to_share; - resource that is already shared with another xconn
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
STATUS ActionReConfigResForExistingXcon(void *payload)
{
    SVM_PL_RECONFIG_XCONN  *pld = (SVM_PL_RECONFIG_XCONN *)payload;
    CORE_CONNECTION *pcc = NULL;
    CORE_CONNECTION *share_pcc = NULL;
    PRODUCER_DEV_TYPE prod_dev_type = PDT_UNSPECIFIED;
    STATUS status = ERROR;
    XC_STATE_MACHINE xc_state = XC_AVAILABLE;
    XC_FRONTEND_PRODUCER *pprod = NULL;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifndef ENABLE_DEMUX_SHARING
    CONSUMER_DEV_TYPE cons_dev_type;
    CONN_PATH  conn_path;
#endif

    do
    {
        if(NULL == pld)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                "pld is null"));
            break;
        }

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
            "request for xconnection [%d]",pld->xconnection));

        if(OK != XCIsValid(pld->xconnection, &xc_state))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                "XCIsValid is failed"));
            break;
        }

        if(xc_state <= XC_PENDING)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                "(xc_state <= XC_PENDING)"));
            break;
        }

        if(XCGetCoreConnection(pld->xconnection, &pcc) != OK)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                "XCGetCoreConnection is failed for xconnection [%d]",pld->xconnection));
            break;
        }

        if((pcc->pprod == NULL) || (pcc->pdemux == NULL))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                "((pcc->pprod == NULL) || (pcc->pdemux == NULL))"));
            break;
        }

        if((pcc->is_xcon_reconfig > XC_RECONFIG_AVAILABLE) && (pcc->is_xcon_reconfig < XC_RECONFIG_CURRENTLY_NOT_ALLOWED))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                "is_xcon_reconfig of xconnection [%d] is not in XC_RECONFIG_AVAILABLE or XC_RECONFIG_CURRENTLY_NOT_ALLOWED state (%d)",
                pld->xconnection,
                pcc->is_xcon_reconfig));
            /* Since this is not an error; reconfig of the xconn might have been completed earlier, status is made as OK */
            status = OK;
            break;
        }
        if( (pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
            (pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD) ||
            (pcc->conn_type == XCONNTYPE_LIVE_PAUSE_RECORD) )
        {
            status = OK;
            pprod = (XC_FRONTEND_PRODUCER *)pcc->pprod;
            if (XCGetCoreConnection(pcc->existing_xconnection, &share_pcc) == OK)
            {
                /* If the requested xconn is sharing resource with another xconn,
                 * secondary xconn should be re-configured after primary xconn re-configuration is done
                 */
                if(share_pcc->is_xcon_reconfig != XC_RECONFIG_CONFIGURED)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                        "Sharing primary Xconn[%d] is not configured hence current xconn[%d] cannot be reconfigured now",
                        pcc->existing_xconnection,
                        pcc->xconnection));
                    if(share_pcc->is_xcon_reconfig == XC_RECONFIG_CURRENTLY_NOT_ALLOWED)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                            "Sharing primary Xconn[%d] reconfig is not allowed hence current xconn[%d] cannot be reconfigured now",
                            pcc->existing_xconnection,
                            pcc->xconnection));
                        pcc->is_xcon_reconfig = XC_RECONFIG_CURRENTLY_NOT_ALLOWED;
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
                            (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                        }
#endif
                    }
                    status = OK;
                    break;
                }
            }
            if ((NULL != pprod) &&
                (pprod->current_service.signal_quality_enabled == TRUE))
            {
                 /* If the requested xconn is sharing is sharing for tuning monitoring ,
                            * then reconfig cannot be done and post not locked to xtv
                    */
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                    "signal quality is monitored on xconn[%d] of type[%d] hence no reconfig",
                    pcc->xconnection,
                    pcc->conn_type));
                pcc->is_xcon_reconfig = XC_RECONFIG_CURRENTLY_NOT_ALLOWED;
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
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcc->xconnection, XCONN_CONNECT_RESULT_WARN_TUNE_FAILED);
                }
#endif
                status = OK;
                break;
            }

            /* make the reconfiguration state as XC_RECONFIG_TRIGGERED */
            pcc->is_xcon_reconfig = XC_RECONFIG_TRIGGERED;

            /* Free prod and demux resources */
            XCFreeXConnProdDemux(pcc);
            pcc->pprod = NULL;
            pcc->pdemux = NULL;

            /* State is made as pending to trigger re-allocating the prod and demux */
            pcc->state = XC_PENDING;

            if(OK != XCGetDeviceTypeFromXLocatorAndFE(&pcc->src_cfg, pld->frontend_type, &prod_dev_type))
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                    "XCGetDeviceTypeFromXLocatorAndFE is failed"));
                break;
            }

            /* set the hybrid service front end */
            pcc->xc_reconfig_prod_dev_type = prod_dev_type;
            SetFrontEndForHybridService(ConvertCoreDelTagToAPIFEType(GetDeliveryDescTagFromProdType(prod_dev_type)));

            if(NULL == share_pcc)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                    "xconn [%d] is primary one, re-config in progress",pcc->xconnection));

                pcc->existing_xconnection = XCONNECTION_INVALID;
                XCAddPendingProducer(&pcc->src_cfg, prod_dev_type);
                ActionCheckPendingXConnections(NULL);
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                    "xconn [%d] is secondary one of xconn [%d], re-config in progress",
                    pcc->xconnection,
                    pcc->existing_xconnection));

                if(XCRequestConfigureSharingXConnection(pcc, pld->resource_to_share)== OK)
                {
#ifndef ENABLE_DEMUX_SHARING
                    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
                    conn_path.cons_no = pcc->pcons->cons_device.dev_no;
                    conn_path.producer_no = pcc->pprod->prod_device.dev_no;
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon", "prod_fe[%d]", pcc->pprod->selected_fe));
                    status = RESGetDemux(   DEVICE_UNALLOCATED,
                                                pcc->pprod->selected_fe,
                                                cons_dev_type,
                                                &conn_path );
                    /* Get connection array from resource manager */
                    if(status == OK)
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon", "Alloc D => %d -> %d -> %d", conn_path.producer_no,conn_path.demux_no,conn_path.cons_no));
                        /* Get Demux */
                        XCGetDemux(conn_path.demux_no, pcc);
                    }
                    else
                    {
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon", "Demux not available"));
                        status = NO_RESOURCE_AVAILABLE;
                        break;
                    }
#endif /*ENABLE_DEMUX_SHARING*/

                        status = InitXConnResources(pcc);
                        XCSendEventsOnCreation(pcc);
                        pcc->is_xcon_reconfig = XC_RECONFIG_CONFIGURED;

                }
                else
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
                        "XCRequestConfigureSharingXConnection is failed"));
                    status = NOT_OK;
                }
            }
        }
    }
    while(0);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionReConfigResForExistingXcon",
        "status = 0x%x", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UpdateReconfigureState
 *  Description   : Update reconfigure state of the xconn pcc given.
 *  Parameters    : pcc.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void UpdateReconfigureState(CORE_CONNECTION *pcc)
{
    /* since this static function, null check for pcc is not done */
    if(pcc->is_xcon_reconfig == XC_RECONFIG_TRIGGERED)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateReconfigureState",
            "xconn = %d : XC_RECONFIG_CONFIGURED",
            pcc->xconnection));
        pcc->is_xcon_reconfig = XC_RECONFIG_CONFIGURED;
    }
}

/*******************************************************************************
 *
 *  Function Name : CheckAndTriggerReconfigure
 *  Description   : Get secondary shared xconn on the given xconn and request reconfiguration.
 *  Parameters    : pcc, reconfig_state
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void CheckAndTriggerReconfigure(CORE_CONNECTION *pcc, XC_RECONFIG_STATE_MACHINE reconfig_state)
{
    SVM_PL_RECONFIG_XCONN reconfig_payload = {0};
    CORE_CONNECTION *share_pcc = NULL;
    FRONTEND_TYPE frontend_type = INVALID_FRONTEND;

    if((OK == XCGetSharedCoreConn(pcc->xconnection, &share_pcc)) && (share_pcc->state == XC_CONFIGURED)) /* Get Secondary xconn which is valid */
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndTriggerReconfigure",
            "primary xconn = %d sharing xconn = %d.which needs to be reconfigured whose is_xcon_reconfig = %d",
            pcc->xconnection,
            share_pcc->xconnection,
            share_pcc->is_xcon_reconfig));
        if(OK == ConvertCoreFrontEndTypeToApiType(&frontend_type, pcc->xc_reconfig_prod_dev_type))
        {
            if(share_pcc->is_xcon_reconfig == reconfig_state)
            {
                reconfig_payload.xconnection = share_pcc->xconnection;
                reconfig_payload.frontend_type = GetXTVTunerTypeFromAPIType(frontend_type);
                reconfig_payload.resource_to_share = XRESOURCE_TYPE_TUNER;
                if(OSQEasyPost(&reconfig_payload, sizeof(SVM_PL_RECONFIG_XCONN), SVM_EV_QUEUE,
                            OSGetTaskID(), SVM_TASK, SVM_EV_XCON_RECONFIG_RESOURCE)!= OK)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndTriggerReconfigure",
                        "SVM_EV_XCON_RECONFIG_RESOURCE post failed"));
                }

            }
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckAndTriggerReconfigure",
                "ConvertCoreFrontEndTypeToApiType failed for xc_reconfig_prod_dev_type = %d", pcc->xc_reconfig_prod_dev_type));
        }
    }
}

/******************************************************************************
 *
 *  Function Name : XCGetSharedCoreConn
 *
 *  Description   : Get the shared xconn.
 *
 *  Parameters    : IN : xconn
 *                  OUT: shared xconn
 *
 *  Changes       : NONE.
 *
 *  Returns       : OK if successful else NOT_OK
 *
 ******************************************************************************/
static STATUS XCGetSharedCoreConn(XCONNECTION xconnection, CORE_CONNECTION **shared_xconn_pcc)
{
    STATUS status = NOT_OK;
    int slot = 0;
    CORE_CONNECTION *pcc = NULL;

    if((XCGetCoreConnection(xconnection, &pcc) == OK) && (NULL != shared_xconn_pcc))
    {
        if(XCONNECTION_INVALID != pcc->existing_xconnection)
        {
            /* Given xconn is secondary xconn which is sharing resource with existing_xconnection */
            status = XCGetCoreConnection(pcc->existing_xconnection, shared_xconn_pcc);
        }
        else
        {
            /* Given xconn is primary. Check whether any other xconn (secondary) is sharing resource with xconnection */
            for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
            {
                if((xc_core_connections[slot].state != XC_AVAILABLE) &&
                   (xconnection == xc_core_connections[slot].existing_xconnection))
                {
                    *shared_xconn_pcc = &xc_core_connections[slot];
                    status = OK;
                    break;
                }
            }
        }
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : XCIsXconnProdOnReqFE
 *
 *  Description   : Find if xconn producer is on requested frontend type
 *
 *  Parameters    : IN : xconn and xconn_prod_type
 *
 *  Changes       : NONE.
 *
 *  Returns       : If xconn producer is on requested FrontEnd type return TRUE else FALSE
 *
 ******************************************************************************/
BOOLEAN XCIsXconnProdOnReqFE(XCONNECTION xconnection,PRODUCER_DEV_TYPE xconn_prod_type)
{
    BOOLEAN isXconnOnReqFE          = FALSE;
    CORE_CONNECTION  *pccon         = NULL;

    if(OK == (XCGetCoreConnection(xconnection,&pccon)) && (NULL != pccon->pprod))
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCIsXconnProdOnReqFE",
                "xconnection[%d] given_prod_type[%d] reconfig[%d] primary_prod[%d] reconfig_prod[%d]",
                xconnection, xconn_prod_type, pccon->is_xcon_reconfig, pccon->pprod->selected_fe, pccon->xc_reconfig_prod_dev_type));
        /*If the xconn is reconfig then check the reconfig prod type If the xconn is not reconfig then check the primary prod type */
        if((((pccon->is_xcon_reconfig > XC_RECONFIG_AVAILABLE) && (pccon->is_xcon_reconfig < XC_RECONFIG_CURRENTLY_NOT_ALLOWED)) && (xconn_prod_type == pccon->xc_reconfig_prod_dev_type)) ||
            (((XC_RECONFIG_AVAILABLE == pccon->is_xcon_reconfig) || (XC_RECONFIG_CURRENTLY_NOT_ALLOWED == pccon->is_xcon_reconfig)) && (xconn_prod_type == pccon->pprod->selected_fe)))
        {
            isXconnOnReqFE = TRUE;
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCIsXconnProdOnReqFE",
                "isXconnOnReqFE = %d", isXconnOnReqFE));
    return isXconnOnReqFE;
}
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/******************************************************************************
 *  Function Name : GetXconnTypeString
 *  Description   : Convert xconn type to string for display
 *  Parameters    : IN : xconn type
 *                  IN : ch num
 *                  IN/OUT : buffer
 *                  IN : buffer size
 *  Changes       : NONE.
 *  Returns       : OK
 ******************************************************************************/
static STATUS GetXconnTypeString(XCONNTYPE conn_type, USHORT ch_no, BOOLEAN rb_flag, BYTE *xconn_type_string, UBYTE xconn_type_string_size)
{
    STATUS status = OK;

    /* Null check is not done for input argument since it is assumed that caller is sending non-null value */

    switch(conn_type)
    {
        case XCONNTYPE_LIVE_VIEWING:
            snprintf((char *)xconn_type_string,xconn_type_string_size,"LIVE [%d]",ch_no);
            break;

        case XCONNTYPE_SCHEDULED_RECORD:
            if(TRUE == rb_flag)
            {
                snprintf((char *)xconn_type_string,xconn_type_string_size,"RB    [%d]",ch_no);
            }
            else
            {
                snprintf((char *)xconn_type_string,xconn_type_string_size,"REC  [%d]",ch_no);
            }
            break;

        default:
            /* Apart from Live and Record, other xconn types are not handled */
            status = NOT_OK;
            break;
    }

    return status;
}

/******************************************************************************
 *  Function Name : GetFrontEndTypeString
 *  Description   : Convert front end type to string for display
 *  Parameters    : IN : front end type
 *                  IN/OUT : buffer
 *                  IN : buffer size
 *  Changes       : NONE.
 *  Returns       : None
 ******************************************************************************/
static void GetFrontEndTypeString(PRODUCER_DEV_TYPE selected_fe, BYTE *frontend_type_string, UBYTE frontend_type_string_size)
{
    /* Null check is not done for input argument since it is assumed that caller is sending non-null value */

    switch(selected_fe)
    {
        case PDT_SATFRONTEND:
            snprintf((char *)frontend_type_string,frontend_type_string_size,"SAT ");
            break;

        case PDT_MEMORYFRONTEND:
        case PDT_IPFRONTEND:
            snprintf((char *)frontend_type_string,frontend_type_string_size,"IP    ");
            break;

        default:
            /* Apart from SAT and IP, other front ends are not handled */
            break;
    }
}

/******************************************************************************
 *  Function Name : GetLockedStatusString
 *  Description   : Convert locked status to string for display
 *  Parameters    : IN : lock/service status
 *                  IN/OUT : buffer
 *                  IN : buffer size
 *  Changes       : NONE.
 *  Returns       : None
 ******************************************************************************/
static void GetLockedStatusString(CORE_CONNECTION *pcc, BYTE *status_string, UBYTE status_string_size)
{
    /* Null check is not done for input argument since it is assumed that caller is sending non-null value */

    if(pcc->service_state.status < SS_NO_SIGNAL_LOCK)
    {
        snprintf((char *)status_string,status_string_size,"NotAvail ");
    }
    else if(SS_NO_SIGNAL_LOCK == pcc->service_state.status)
    {
        snprintf((char *)status_string,status_string_size,"NotLocked");
    }
    else if(pcc->service_state.status > SS_NO_SIGNAL_LOCK)
    {

        if(PDT_IPFRONTEND == pcc->pprod->selected_fe)
        {
            IPFrontEndGetLockedStatusString(
                pcc,
                status_string,
                status_string_size);
        }
        else
        {
            /* All states more than not_locked are considered as locked here */
            snprintf((char *)status_string,status_string_size,"Locked");
        }
    }
}
/******************************************************************************
 *  Function Name : IPFrontEndGetLockedStatusString
 *  Description   : Convert locked status to string for display
 *  Parameters    : IN : lock/service status
 *                  IN/OUT : buffer
 *                  IN : buffer size
 *  Changes       : NONE.
 *  Returns       : None
 ******************************************************************************/
static void IPFrontEndGetLockedStatusString(CORE_CONNECTION *pcc, BYTE *status_string, UBYTE status_string_size)
{
    XCONNTYPE curr_xconn_type = XCONNTYPE_INVALID;
    (void)XCGetXconnType(pcc->xconnection, &curr_xconn_type);
    if(pcc->state >= XC_ESTABLISHED)
    {
        if (curr_xconn_type == XCONNTYPE_LIVE_VIEWING)
        {
            if(TRUE == ValidComponentInNewPmt(pcc->xconnection, XCGetServiceId(pcc)))
            {
                /* All states more than not_locked are considered as locked here */
                snprintf((char *)status_string,status_string_size,"Locked");
            }
            else
            {
                snprintf((char *)status_string,status_string_size,"NotLocked");
            }
        }
        else /* (curr_xconn_type == XCONNTYPE_NULL_CONSUMER) */
        {
            snprintf((char *)status_string,status_string_size,"Locked(Beta)");
        }
    }
    else if(pcc->state == XC_CONFIGURED)
    {
        if (curr_xconn_type == XCONNTYPE_LIVE_VIEWING)
        {
            snprintf((char *)status_string,status_string_size,"NotLocked");
        }
        else
        {
            snprintf((char *)status_string,status_string_size,"NotLocked(Beta)");
        }
    }
    else /* (pcc->state < XC_CONFIGURED) */
    {
        snprintf((char *)status_string,status_string_size,"NotAvail ");
    }
}
/******************************************************************************
 *  Function Name : GetDeliveryInfoString
 *  Description   : Convert delivery info to string for display
 *  Parameters    : IN : core connection
 *                  IN/OUT : buffer
 *                  IN : buffer size
 *  Changes       : NONE.
 *  Returns       : None
 ******************************************************************************/
static void GetDeliveryInfoString(CORE_CONNECTION *pcc, BYTE *del_info_string, UBYTE del_info_string_size, BOOLEAN fetch_si_xconn_info)
{
    DELIVERY_DESC delivery = {0};
    SERVICE_REF xconn_service_ref = {0};
    LNB_PARAMS_EX lnb_config = {0};
    ULONG signal_frequency = 0;
    ULONG switch_point = 0;
    ULONG min_frequency = 0;
    ULONG max_frequency = 0;
    ULONG bytes_written = 0;
#ifdef IP_STACK_USED
    struct in_addr ip_addr = {0};
#endif

    /* Null check is not done for input argument since it is assumed that caller is sending non-null value */

    GetCurrentServiceRef(pcc, &xconn_service_ref);

    delivery.tag = GetDeliveryDescTagFromProdType((ULONG)pcc->pprod->selected_fe);
    if((FALSE == fetch_si_xconn_info) || ((TRUE == fetch_si_xconn_info) && (DT_SAT_DELIVERY_SYSTEM == delivery.tag)))
    {
        (void)GetDeliveryDescriptor(&xconn_service_ref, &delivery);
    }
    else
    {
        GetNULLConsumerDescriptor(&delivery);
    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDeliveryInfoString","del_tag = 0x%x",delivery.tag));

    switch(delivery.tag)
    {
        case DT_SAT_DELIVERY_SYSTEM:

            GetLNBParams(pcc->pprod->prod_device.dev_no, &lnb_config, &delivery);
            signal_frequency = (ConvertBCD(delivery.network.satellite.frequency) * 10);

            bytes_written += snprintf((char *)del_info_string,del_info_string_size,"%ld MHz     ",(signal_frequency / 1000));

            if(DVB_POLARISATION_H == delivery.network.satellite.polarisation)
            {
                bytes_written += snprintf((char *)del_info_string+bytes_written,del_info_string_size-bytes_written,"H");
            }
            else
            {
                bytes_written += snprintf((char *)del_info_string+bytes_written,del_info_string_size-bytes_written,"V");
            }

            (void)GetRfRange((ULONG)pcc->pprod->selected_fe, pcc->pprod->prod_device.dev_no, &min_frequency, &max_frequency);
            switch_point = CalculateSwitchPoint(min_frequency, signal_frequency, &lnb_config);

            if (signal_frequency >= switch_point)
            {
                bytes_written += snprintf((char *)del_info_string+bytes_written,del_info_string_size-bytes_written,"/H  ");
            }
            else
            {
                bytes_written += snprintf((char *)del_info_string+bytes_written,del_info_string_size-bytes_written,"/L  ");
            }

            break;
#ifdef IP_STACK_USED
        case DT_IP_DELIVERY_SYSTEM:
            ip_addr.s_addr = delivery.network.ip.address.ip_address.address.IPv4_Address;
            snprintf((char *)del_info_string,del_info_string_size,"%s : %d",
                inet_ntoa(ip_addr),
                delivery.network.ip.port);
            break;
#endif
        default:
            /* Apart from SAT and IP, other delivery are not handled */
            break;
    }
}

/******************************************************************************
 *  Function Name : GetXconnInfoString
 *  Description   : Convert Xconn info to string for display
 *  Parameters    : IN : core connection
 *                  IN : xconn type string
 *                  IN/OUT : buffer
 *                  IN : buffer size
 *  Changes       : NONE.
 *  Returns       : OK if successful else NOT_OK
 ******************************************************************************/
static STATUS GetXconnInfoString(CORE_CONNECTION *pcc, BYTE *xconn_type_string, BYTE *xconn_info_string, UBYTE xconn_info_string_size, BOOLEAN fetch_si_xconn_info)
{
    STATUS status = NOT_OK;
    BYTE frontend_type_string[XCONN_DEBUG_DETAILS_FRONTEND_TYPE_LENGTH];
    BYTE delivery_info_string[XCONN_DEBUG_DETAILS_DEL_INFO_LENGTH];
    BYTE locked_status_string[XCONN_DEBUG_DETAILS_LOCK_STATUS_LENGTH];

    /* Null check is not done for input argument since it is assumed that caller is sending non-null value */

    if(NULL != pcc->pprod)
    {
        status = OK;

        memset(frontend_type_string,0x0,sizeof(frontend_type_string));
        memset(delivery_info_string,0x0,sizeof(delivery_info_string));
        memset(locked_status_string,0x0,sizeof(locked_status_string));

        GetFrontEndTypeString(
            pcc->pprod->selected_fe,
            frontend_type_string,
            sizeof(frontend_type_string));

        GetDeliveryInfoString(
            pcc,
            delivery_info_string,
            sizeof(delivery_info_string),
            fetch_si_xconn_info);

        GetLockedStatusString(
            pcc,
            locked_status_string,
            sizeof(locked_status_string));
        snprintf((char *)xconn_info_string,xconn_info_string_size,"%s : %s : %s - %s",
            xconn_type_string,
            frontend_type_string,
            delivery_info_string,
            locked_status_string);

        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetXconnInfoString"," %s",xconn_info_string));
    }

    return status;
}

/******************************************************************************
 *  Function Name : FetchMediaConnDiagnosticInfo
 *  Description   : Get Media connection diagnostic information
 *  Parameters    : IN : buffer to get diag info
 *                  IN : buffer size
 *  Changes       : NONE.
 *  Returns       : OK
 ******************************************************************************/
STATUS FetchMediaConnDiagnosticInfo(UBYTE * buf,USHORT buffer_size)
{
    BYTE *buffer = NULL;
    USHORT slot = 0;
    BYTE xconn_info_string[XCONN_DEBUG_DETAILS_MAX_LENGTH];
    BYTE xconn_type_string[XCONN_DEBUG_DETAILS_XCONN_TYPE_LENGTH];
    XCONNECTION xconn_list[XCONN_DEBUG_DETAILS_MAX]  =
                                 {XCONNECTION_INVALID,  /* Live */
                                  XCONNECTION_INVALID,  /* Rec1 */
                                  XCONNECTION_INVALID,  /* Rec2 */
                                  XCONNECTION_INVALID}; /* SI   */
    CORE_CONNECTION *pcc = NULL;
    SERVICE_REF xconn_service_ref = {0};
    USHORT ch_no = 0;
    USHORT live_ch_no = 0;
    BOOLEAN rb_flag = FALSE;
#ifdef ENABLE_XTV_SUPPORT
    XCONN_EXT_INFO xconn_ext_info;
#endif
    ULONG bytes_written = 0;
    BOOLEAN fetch_si_xconn_info = FALSE;

    /* Null check is not done for input argument since it is assumed that caller is sending non-null value */
    buffer=(BYTE *)buf;
    memset(buffer,0x0,buffer_size);

    XCGetLock();    /* Lock semaphore because we are going to access directly
                    to core connection parameters */

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
    XCXconnStatusDebug();
#endif

    for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
    {
        if(XCONNECTION_INVALID == xc_core_connections[slot].xconnection) continue;
        if(xc_core_connections[slot].state < XC_CONFIGURED) continue; /* xconn greater than XC_CONFIGURED is considered to get valid xconn */

        if(NULL != xc_core_connections[slot].pprod)
        {
            if(XCONNTYPE_LIVE_VIEWING == xc_core_connections[slot].conn_type)
            {
                xconn_list[XCONN_DEBUG_DETAILS_LIVE] = xc_core_connections[slot].xconnection;
                GetCurrentServiceRef(&xc_core_connections[slot], &xconn_service_ref);
                (void)APIServiceRefToPseudoCh(&xconn_service_ref, &live_ch_no, BAT);
            }
            else if(XCONNTYPE_SCHEDULED_RECORD == xc_core_connections[slot].conn_type)
            {
                if(XCONNECTION_INVALID == xconn_list[1])
                {
                    xconn_list[1] = xc_core_connections[slot].xconnection;
                }
                else
                {
                    xconn_list[2] = xc_core_connections[slot].xconnection;
                }
            }
            if(GetCommonXconnectionNumber() == xc_core_connections[slot].xconnection)
            {
                xconn_list[XCONN_DEBUG_DETAILS_SI] = xc_core_connections[slot].xconnection;
            }
        }
    }

    bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"********Connection Info*****************\n");

    for (slot = 0; slot < XCONN_DEBUG_DETAILS_MAX; slot++)
    {
        memset(xconn_type_string,0x0,sizeof(xconn_type_string));
        memset(xconn_info_string,0x0,sizeof(xconn_info_string));
        rb_flag = FALSE;

        if(XCONNECTION_INVALID == xconn_list[slot])
        {
            continue;
        }

        if(OK != XCGetCoreConnection(xconn_list[slot], &pcc))
        {
            continue;
        }

        if(XCONN_DEBUG_DETAILS_SI == slot)
        {
            fetch_si_xconn_info = TRUE;
            snprintf((char *)xconn_type_string,sizeof(xconn_type_string),"SI             ");
        }
        else
        {
            GetCurrentServiceRef(pcc, &xconn_service_ref);

            if(OK != APIServiceRefToPseudoCh(&xconn_service_ref, &ch_no, BAT))
            {
                /* If channel number is not found, need not show entry */
                continue;
            }

#ifdef ENABLE_XTV_SUPPORT

            if(XCONNTYPE_SCHEDULED_RECORD == pcc->conn_type)
            {
                memset(&xconn_ext_info,0x0,sizeof(xconn_ext_info));
                if((X_OK == X48_GetXconnExtendedInfo(xconn_list[slot],
                                                    RECORD_EXT_INFO,
                                                    &xconn_ext_info)) &&
                   (CONTENT_TYPE_RB == xconn_ext_info.INFO.record.recording_con_type))
                {
                    rb_flag = TRUE;
                }
            }
#endif /*ENABLE_XTV_SUPPORT*/

            (void)GetXconnTypeString(
                pcc->conn_type,
                ch_no,
                rb_flag,
                xconn_type_string,
                sizeof(xconn_type_string));
        }

        if(OK == GetXconnInfoString(
                pcc,
                xconn_type_string,
                xconn_info_string,
                sizeof(xconn_info_string),
                fetch_si_xconn_info))
        {
            bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"%s\n",xconn_info_string);
        }
    }

bytes_written += snprintf((char *)buffer+bytes_written,buffer_size-bytes_written,"*********************************************\n");

    XCFreeLock();

    return OK;
}

/******************************************************************************
 *  Function Name : XCDiagGetLiveXConnDetails
 *  Description   : Get Media connection diagnostic information
 *  Parameters    : IN : buffer to get diag info
 *                  IN : buffer size
 *  Changes       : NONE.
 *  Returns       : OK
 ******************************************************************************/
STATUS XCDiagGetLiveXConnDetails(USHORT *ch_no, SERVICE_REF *service_ref)
{
    XCONNECTION xconnection = XCONNTYPE_INVALID;
    STATUS  status = NOT_OK;

    (void)XCGetLock();    /* Called by other tasks, we need to lock */
    status = XCGetXconnByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
    (void)XCFreeLock();
    if(status == OK)
    {
        status = XCGetServiceRef(xconnection, service_ref);
        if(status == OK)
        {
            status = APIServiceRefToPseudoCh(service_ref, ch_no, BAT); /* EITSC_OPEN_FILTER_MONITORING AB Comment : Is BAT OK for all the projects? */
        }
    }
    return status;
}
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
/*******************************************************************************
 *
 *  Function Name : XCCompareXconnHandle
 *  Description      :compares given xconn handle with pcc xcon handle
 *
 *  Parameters     : xconn - xconn with which pcc structure xconn handle can be extract
                            xconn_handle - given xconn handle which will be validated against pcc xconn handle
 *  Changes         :
 *  Returns          :  XC_HANDLE_OK if handle found
 *                          XC_HANDLE_INVALID_XCONN if given xconn not found
 *                          XC_HANDLE_NOT_IMPLEMENTED except for sat, handle is not implemented as of now
                            XC_HANDLE_MISMATCH if request handle is not match with pcc xconn handle
 *
 ******************************************************************************/
XCONN_HANDLE_STATUS XCCompareXconnHandle(XCONNECTION xconn, XCONNECTION_HANDLE req_xc_handle)
{
    XCONN_HANDLE_STATUS status = XC_HANDLE_OK;
    CORE_CONNECTION * pcc = NULL;
    UBYTE delivery_tag = 0;

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCompareXconnHandle","xconn[%d] given req_xc_handle[%lu]",xconn, req_xc_handle));
        (void)XCGetCoreConnection(xconn, &pcc);
        if(NULL == pcc)
        {
            status = XC_HANDLE_INVALID_XCONN;
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCompareXconnHandle","xconn[%d] not found",xconn));
        }
        else
        {
            delivery_tag = GetDeliveryDescTagFromProdType((ULONG)pcc->pprod->selected_fe);
            if((UBYTE)DT_SAT_DELIVERY_SYSTEM != delivery_tag)
            {
                status = XC_HANDLE_NOT_IMPLEMENTED;
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCompareXconnHandle","delivery_tag[%d] is not satellite hence handle validation is not implemented",delivery_tag));
            }
            else
            {
                if(pcc->xconn_handle != req_xc_handle)
                {
                    status = XC_HANDLE_MISMATCH;
                    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCompareXconnHandle","given req_xc_handle[%lu] is not same as pcc_xchandle[%lu]",req_xc_handle, pcc->xconn_handle ));
                }
            }
        }
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCCompareXconnHandle","xc_handle_status[%d] ",status));
return status;
}

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
static BOOLEAN IsMulticastContent(CORE_CONNECTION *pcc)
{
    STATUS status                            = ERROR;
    XCONNECTION xconn                        = pcc->xconnection;
    PRODUCER_DEV_TYPE producer_type          = PDT_UNSPECIFIED;
    PRODUCER_DEV_SUB_TYPE producer_sub_type  = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
    BOOLEAN is_multicast_content             = FALSE;

    if(IPMC_OTT_MODE== GetInstallationMode())
    {
#ifdef CDI
        status = COREGetProducerDevInfo(xconn, &producer_type, &producer_sub_type);
#endif
        if(OK == status)
        {
            switch(producer_type)
            {
                case PDT_MEMORYFRONTEND:
                    if(PRODUCER_DEV_SUB_TYPE_IPSTREAMING == producer_sub_type)
                    {
                        /* Memory FE based IPMC live viewing*/
                        is_multicast_content = TRUE;
                    }
                    break;

                case PDT_FILE:
                    if(PRODUCER_DEV_SUB_TYPE_IPSTREAMING == producer_sub_type)
                    {
                        /* IPMC content playback from disk */
                        is_multicast_content = TRUE;
                    }
                    break;
            }
        }
    }

    return (is_multicast_content);
}

BOOLEAN IsSourceABR(XLOCATOR*  pSrc)
{
    XUSHORT temp = 0;
    SERVICE_REF tmp_srv_ref = {0};
    IP_DELIVERY_DESC_EX this_delivery_params = {0};

    temp = (XUSHORT)(pSrc->type.event.original_network_id[0]);        /* nasty... */
    temp = (XUSHORT)((temp<<8) | (pSrc->type.event.original_network_id[1]));
    tmp_srv_ref.original_network_id = temp;

    temp = (XUSHORT)(pSrc->type.event.transport_stream_id[0]);
    temp = (XUSHORT)((temp<<8) | (pSrc->type.event.transport_stream_id[1]));
    tmp_srv_ref.transport_stream_id = temp;

    temp = (XUSHORT)(pSrc->type.event.service_id[0]);
    temp = (XUSHORT)((temp<<8) | (pSrc->type.event.service_id[1]));
    tmp_srv_ref.service_id = temp;

    if(( OK == GetNwfDeliveryParams(&tmp_srv_ref,&this_delivery_params)) && (HTTP_ABR_PLAYBACK == this_delivery_params.del_type))
    {
         return TRUE;
    }
    return FALSE;
}

BOOLEAN IsMaxXconnsForABRReached(void)
{
   USHORT slot                              = 0;
   STATUS status                            = ERROR;
   USHORT NoOfAbrXconn                      = 0;
   BOOLEAN Is_MaxXconns_ForABR_Reached      = FALSE;
   PRODUCER_DEV_TYPE producer_type          = PDT_UNSPECIFIED;

   for (slot = 0; slot < MAX_XCONNECTIONS; slot++)
   {
      CORE_CONNECTION *pcc = &xc_core_connections[slot];
      if((pcc->state != XC_AVAILABLE) && (IsSourceABR(&pcc->src_cfg)))
      {
         if(++NoOfAbrXconn > CORE_MAX_NW_FE_USED_FOR_OTT)
         {
               Is_MaxXconns_ForABR_Reached = TRUE;
               break;
         }
      }
   }
   return Is_MaxXconns_ForABR_Reached;
}
#endif

#ifdef NSK2_NEXUS
/******************************************************************************
 *
 *  Function Name : CORE_GetPidChannel
 *
 *  Description   : Returns the Nexus Pid Channel corresponding to the ES pid
 *
 *  Parameters    : XCONNECTION xconn
 *                  USHORT es_pid
 *                  UBYTE stream_type
 *
 *  Changes       : NONE.
 *
 *  Returns       : NEXUS_PidChannelHandle
 *
 ******************************************************************************/
NEXUS_PidChannelHandle CORE_GetPidChannel(XCONNECTION xconn,USHORT es_pid, UBYTE stream_type)
{
    NEXUS_PidChannelHandle pid_channel_hdl = NULL;
    UBYTE hdi_es_type;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_GetPidChannel","xconn[%d] es_pid[%d] stream_type[%d]",xconn,es_pid,stream_type));
    hdi_es_type =  GetHdiEstypeFromStreamtype(stream_type);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_GetPidChannel","GetHdiEstypeFromStreamtype returned[0x%x]",hdi_es_type));

    if((xconn!= XCONNECTION_INVALID) && (0 != hdi_es_type))
    {
        pid_channel_hdl = HDISHIM_GetPidChannel(xconn,es_pid,hdi_es_type);
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_GetPidChannel","HDISHIM_GetPidChannel returned[0x%x]",pid_channel_hdl));
    }

    return pid_channel_hdl;
}

/******************************************************************************
 *
 *  Function Name : GetHdiEstypeFromStreamtype
 *
 *  Description   : Returns the HDI ES type correcponding to the Stream type
 *
 *  Parameters    : UBYTE stream_type
 *
 *  Changes       : NONE.
 *
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE GetHdiEstypeFromStreamtype(UBYTE stream_type)
{
    UBYTE hdi_es_type = 0;

    switch(stream_type)
    {
            case MPEG_1_AUDIO:
                hdi_es_type = ESD_AUDIO;
                break;

            case MPEG_2_AUDIO:
                hdi_es_type = ESD_AUDIO;
                break;

            case MPEG_4_AUDIO:
                hdi_es_type = ESD_AUDIO_MPEG4;
                break;

            case MPEG_4_AAC_AUDIO:
                hdi_es_type = ESD_AUDIO_MPEG4_HE_AAC;
                break;

            case MPEG_2_AAC_AUDIO:
                 hdi_es_type =ESD_AUDIO_MPEG2_AAC;
                break;

            case MPEG_1_VIDEO:
            case MPEG_2_VIDEO:
                hdi_es_type = ESD_VIDEO;
                break;

            case MPEG_4_VIDEO:
                hdi_es_type = ESD_VIDEO_MPEG4;
                break;

            default:
                hdi_es_type = 0x00; /* invalid value */
                break;
        }
    return hdi_es_type;
}
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
/*******************************************************************************
 *
 *  Function Name : XCGetIpcStreamingType
 *  Description   : Returns the content type of ipc streaming : whether it is
                        live streaming (or) content streaming (or) rb streaming
 *
 *  Parameters    : [IN]  CORE_CONNECTION *pcc
                    [OUT] ipc_streaming_content_type
 *  Changes       :
 *  Returns       : X_OK if operation is successful. Else NOT_OK
 *
 ******************************************************************************/
BOOLEAN XCIsIPCPlayback(CORE_CONNECTION *pcc)
{
    STATUS status = NOT_OK;
    XCONN_EXT_INFO xconn_ext_info;
    BOOLEAN is_ipc_play = FALSE;

    if(pcc!=NULL)
    {
        if (pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
        {
            status = X48_GetXconnExtendedInfo(pcc->xconnection, LIVESTREAMING_IPC_INFO, &xconn_ext_info);

            if(status == X_OK)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCIsIPCPlayback",
                        "ipc_streaming_content_type %d xconn %u",
                        xconn_ext_info.INFO.ipc_param.ipc_streaming_content_type,
                        pcc->xconnection));

                if (xconn_ext_info.INFO.ipc_param.ipc_streaming_content_type != CONTENT_TYPE_LIVE)
                {
                    is_ipc_play = TRUE;
                }
            }
        }
        else
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCIsIPCPlayback",
                    "Not an streaming xconn (xconn type %u xconn %u)",
                    pcc->conn_type,
                    pcc->xconnection));
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "XCIsIPCPlayback","pcc is null"));
    }


    return is_ipc_play;
}
#endif /*ENABLE_MEDIA_GATEWAY_CLIENT*/

#ifdef ENABLE_HOME_TS_UPDATE
STATUS GetAlternateNullConsumerDescriptor( DELIVERY_DESC *delivery, TRANSPORT_REF *transport_ref)
{
    UBYTE i = 0;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STATUS status = NOT_OK;
    STATUS ret_status = NOT_OK;
    UBYTE signal_level = 0;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAlternateNullConsumerDescriptor", "Entry"));
        for (i = 0; i < MAX_XCONNECTIONS; i++)
        {
            if ((xc_core_connections[i].state >= XC_CONFIGURED) &&
                (xc_core_connections[i].xconnection != XCONNECTION_INVALID) &&
                (xc_core_connections[i].conn_type == XCONNTYPE_SCHEDULED_RECORD))
            {
                status = GetSignalStrength(xc_core_connections[i].xconnection, &signal_level);
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAlternateNullConsumerDescriptor",
                "status = %d signal_level=%d xconnection=%d", status, signal_level, xc_core_connections[i].xconnection));
                if((status == OK) && (signal_level != 0))
                {
                     XCGetDeliveryDesc(xc_core_connections[i].xconnection, delivery);
                     (void)CurrentTransportReference(transport_ref, xc_core_connections[i].xconnection);
                     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAlternateNullConsumerDescriptor",
                     "transport_ref %d %d",transport_ref->transport_stream_id,transport_ref->original_network_id));
                     ret_status = OK;
                     break;
                }
            }
         }
        if (ret_status != OK)
        {
            for (i = 0; i < MAX_XCONNECTIONS; i++)
            {
                if ((xc_core_connections[i].state >= XC_CONFIGURED) &&
                    (xc_core_connections[i].xconnection != XCONNECTION_INVALID) &&
                    (xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING))
                {
                    status = GetSignalStrength(xc_core_connections[i].xconnection, &signal_level);
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAlternateNullConsumerDescriptor",
                    "status = %d signal_level=%d xconnection=%d", status, signal_level, xc_core_connections[i].xconnection));
                    if((status == OK) && (signal_level != 0))
                    {
                         XCGetDeliveryDesc(xc_core_connections[i].xconnection, delivery);
                         (void)CurrentTransportReference(transport_ref, xc_core_connections[i].xconnection);
                         XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAlternateNullConsumerDescriptor",
                         "transport_ref %d %d",transport_ref->transport_stream_id,transport_ref->original_network_id));
                         ret_status = OK;
                         break;
                    }
                }
            }
        }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetAlternateNullConsumerDescriptor", "ret_status : %d", ret_status));
    return ret_status;
}
#endif /*ENABLE_HOME_TS_UPDATE*/

#if defined (FEATURE_DAI_SDK)
/*******************************************************************************
 *
 *  Function Name : XCIsLiveXConnection
 *  Description   : Checks the given xcon is Liveviewing xcon or not
 *
 *  Parameters    : xconnection
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN XCIsLiveXConnection (XCONNECTION xconnection)
{
    BOOLEAN isLiveViewing = FALSE;
    XCONNTYPE xcon_type;
    STATUS status = NOT_OK;

    status = XCGetXconnType(xconnection, &xcon_type);

    if((OK == status) && (XCONNTYPE_LIVE_VIEWING == xcon_type))
    {
        isLiveViewing = TRUE;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCIsLiveXConnection","xconn[%d] IsLiveViewing[%d]",xconnection,isLiveViewing));

    return isLiveViewing;
}

/*******************************************************************************
 *
 *  Function Name : XCSetLiveSubstitutionAvailableStatus
 *  Description   : Update substitution enabled flag for the Live xcon
 *
 *  Parameters    : xconnection, isLiveSubstAvailable
 *  Returns       : OK - Updated the flag
 *                  NOT_OK - Failed to update
 *
 ******************************************************************************/
STATUS XCSetLiveSubstitutionAvailableStatus (XCONNECTION xconnection, BOOLEAN isLiveSubstAvailable)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pcc = NULL;

    status = XCGetCoreConnection(xconnection, &pcc);
    if((OK == status) && (XCONNTYPE_LIVE_VIEWING == pcc->conn_type))
    {
        pcc ->isLiveSubstAvailable = isLiveSubstAvailable;
    }
    else
    {
        status = NOT_OK;
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"XCSetLiveSubstitutionAvailableStatus", "Not Live Viewing/Invalid Xcon"));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCSetLiveSubstitutionAvailableStatus","xconn[%d] isLiveSubstAvailable[%d] status[%d]",xconnection,isLiveSubstAvailable, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCIsLiveSubstitutionAvailable
 *  Description   : Checks the given xcon supports live substitution or not
 *
 *  Parameters    : xconnection
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN XCIsLiveSubstitutionAvailable (XCONNECTION xconnection)
{
    BOOLEAN isLiveSubstAvailable = XFALSE;
    STATUS status = OK;
    CORE_CONNECTION *pcc = NULL;

    status = XCGetCoreConnection(xconnection, &pcc);

    if((OK == status) && (XCONNTYPE_LIVE_VIEWING == pcc->conn_type))
    {
        isLiveSubstAvailable = pcc ->isLiveSubstAvailable;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCIsLiveSubstitutionAvailable",
                    "xconn[%d] isLiveSubstAvailable[%d] status[%d]",
                    xconnection,isLiveSubstAvailable, status));

    return isLiveSubstAvailable;
}
#endif /* defined(FEATURE_DAI_SDK) */

#ifdef FEATURE_DAI_SDK
STATUS XCONN_ControlCASystem (XCONNECTION xconnection, BOOLEAN to_enable)
{
    return DAIControlCASystem (xconnection, to_enable);
}
#endif /* FEATURE_DAI_SDK */

/*******************************************************************************
 *
 *  Function Name : XCIsNWFilePlaybackXConnection
 *  Description   : Checks the given xcon is Network File Playback X connection or not
 *
 *  Parameters    : xconnection
 *  Returns       : Returns true if xconn is of type XCONNTYPE_NETWORK_FILE_PLAYBACK,
 *                  false otherwise.
 *
 ******************************************************************************/
BOOLEAN XCIsNWFilePlaybackXConnection (XCONNECTION xconnection)
{
    STATUS      status = NOT_OK;
    BOOLEAN     isNWFilePlayback = FALSE;
    XCONNTYPE   xcon_type;

    status = XCGetXconnType(xconnection, &xcon_type);

    if(status == OK && xcon_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)
    {
        isNWFilePlayback = TRUE;
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCIsNWFilePlaybackXConnection","xconn[%d] isNWFilePlayback[%d]",xconnection,isNWFilePlayback));

    return isNWFilePlayback;
}

/*********************************************************************
 * Function:     XCGetAudioDecoderXconnection
 *
 * Description: Returns the xconnection that is currently associated with Audio decoder
 *
 * Parameters:
 *            None
 * Changes:    None
 * Returns: xconnection or XCONNECTION_INVALID otherwise.
 *
 *********************************************************************/
XCONNECTION XCGetAudioDecoderXconnection(void)
{
    UBYTE i;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    CONTEXT *context_data = NULL;

    for (i = 0; i < MAX_XCONNECTIONS; i++)
    {
        if ((xc_core_connections[i].state > XC_ESTABLISHED) &&
            ((xc_core_connections[i].conn_type == XCONNTYPE_LIVE_VIEWING) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_PLAYBACK) ||
             (xc_core_connections[i].conn_type == XCONNTYPE_VOD_PLAYBACK)||
             (xc_core_connections[i].conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)||
#ifdef ENABLE_USBCAM_SUPPORT
             (xc_core_connections[i].conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING) ||
#endif
             (xc_core_connections[i].conn_type == XCONNTYPE_NETWORK_FILE_PLAYBACK)))
        {
            if (OK == CONTEXT_GetContextByXconnection(xc_core_connections[i].xconnection, &context_data))
            {
                if (INVALID_DEVICE != context_data->decoder_context.audio_decoder_nr[0])
                {
                    xconnection = xc_core_connections[i].xconnection;
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCGetAudioDecoderXconnection", "xconn[%d]", xconnection));
                    break;
                }
            }
        }
    }

    return(xconnection);
}

