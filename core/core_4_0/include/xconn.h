/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  xconn.h
*  Author              :  David White
*  Originated          :  18-12-02
*
*  Description         :  Xconnection management definitions public to the
*                         rest of the core.
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.35  $$Author:   ramaraom  $$Date:   Apr 02 2007 17:05:46  $
******************************************************************************/

#ifndef XCONN_H
#define XCONN_H


/***************************************************************
    LABELS
***************************************************************/

/*    to be used for the first integration in some parts that are not
    been worked out to support xconnections */
#define SINGLE_DECODER_ID        0

/* NSR  configurations */
#ifndef CORE_MAX_NUM_RF_FE
#define CORE_MAX_NUM_RF_FE      (12)
#endif

#ifndef CORE_MAX_NUM_NW_FE
#define CORE_MAX_NUM_NW_FE      (4)
#endif

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
/* For OTT in Sat hybrid / Ipmc Hybrid only one Network
   front end should be used. */

#define CORE_MAX_NW_FE_USED_FOR_OTT    (1)
#endif

#ifndef CORE_MAX_NUM_DEMUX
#define CORE_MAX_NUM_DEMUX      (8)
#endif

#ifndef CORE_MAX_NUM_DECODERS
#define CORE_MAX_NUM_DECODERS   (4)
#endif

#ifndef CORE_MAX_NUM_SHARED_DECODERS
/* each substitution xconnection gets one xc_shared_decoders instance */
#ifdef MAX_CONCURRENT_SUBSTITUTION_XCONNECTIONS
#define CORE_MAX_NUM_SHARED_DECODERS MAX_CONCURRENT_SUBSTITUTION_XCONNECTIONS
#else
#define CORE_MAX_NUM_SHARED_DECODERS   (2) /* Sharing consumer(decoder) for Substitution */
#endif
#endif

#ifndef MAX_NUM_SIMULTANEOUS_RECORDINGS /* Common configuration used with engine & core and has to be defined in memcfg.h */
#define MAX_NUM_SIMULTANEOUS_RECORDINGS  (4)
#endif

#ifndef MAX_CONTENT_TRANSFER_CLIENT_DEVICES
#define MAX_CONTENT_TRANSFER_CLIENT_DEVICES   0
#endif

#ifndef MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS
#define MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS   0
#endif

#define XC_MAX_NUM_DEMUX_GROUPS     CORE_MAX_NUM_DEMUX
#define XC_MAX_NUM_DEMUXES          CORE_MAX_NUM_DEMUX

#define MAX_OPEN_XCONNECTIONS       MAX_NUM_SIMULTANEOUS_RECORDINGS + CORE_MAX_NUM_DECODERS /* Changed the max open xconnections as demux sharing got introduced */

/* Max number of opened files to record */

#define XC_MAX_NUM_RECORD_FILES     MAX_NUM_SIMULTANEOUS_RECORDINGS

#define XC_MAX_NUM_RECORD_XCONN     MAX_NUM_SIMULTANEOUS_RECORDINGS

#define XC_MAX_NUM_PLAY_FILES       CORE_MAX_NUM_DECODERS + MAX_CONTENT_TRANSFER_CLIENT_DEVICES + MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS  /* Changed from 1 to 4 to support multiple playback */

#define XC_MAX_NUM_NULL_CONSUMERS   CORE_MAX_NUM_DEMUX

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
/* PES_FILTER_CONSUMER is used for XCONNTYPE_LDAI_SCD. We only expect 1 XCON of this type */
#define XC_MAX_PESFILTER_CONSUMERS  1u
#else
#define XC_MAX_PESFILTER_CONSUMERS  0u
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#ifdef MAX_CONTENT_TRANSFER_CLIENT_DEVICES
#define XC_MAX_NUM_DUMMY_CONSUMER   MAX_CONTENT_TRANSFER_CLIENT_DEVICES
#else
#define XC_MAX_NUM_DUMMY_CONSUMER   1
#endif


#ifdef ENABLE_MEDIA_GATEWAY
#define XC_MAX_NUM_NETWORK_CONSUMERS  (MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS + MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS)
#else
#define XC_MAX_NUM_NETWORK_CONSUMERS  0
#endif /* ENABLE_MEDIA_GATEWAY */

#define MAX_PRODUCERS (CORE_MAX_NUM_RF_FE    + 2*CORE_MAX_NUM_NW_FE    + XC_MAX_NUM_PLAY_FILES)
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD pes filter consumer is used */
#define MAX_CONSUMERS (CORE_MAX_NUM_DECODERS + XC_MAX_NUM_RECORD_FILES + XC_MAX_NUM_NULL_CONSUMERS + XC_MAX_NUM_NETWORK_CONSUMERS + XC_MAX_PESFILTER_CONSUMERS)
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#define XC_MAX_NUM_LIVE_TO_VERTICAL_OR_HORIZONTAL_XCONN   (XC_MAX_NUM_NETWORK_CONSUMERS)

#ifdef FEATURE_ENABLE_16_TUNERS
#define MAX_PENDING_XCONNECTIONS    16
#else
#define MAX_PENDING_XCONNECTIONS    8
#endif
#define MAX_XCONNECTIONS            (MAX_OPEN_XCONNECTIONS + MAX_PENDING_XCONNECTIONS)
#define MAX_XCONNECTION_NUMBER      (0xFFFFFF00) /* the last 256 bytes are reserved for specific uses or
                                                    use by other components. Eg: SHIM, media streamer etc.*/

/* ULive01170731 */
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
#define XLOCATOR_TYPE_IP (XLOCATOR_TYPE_IP_PROGRAM)
#else /* XTVSER_SUPPORT_OLD_IP_NAMES */
#define XLOCATOR_TYPE_IP (XLOCATOR_TYPE_IP_VOD)
#endif /* !XTVSER_SUPPORT_OLD_IP_NAMES */

/* BEGIN_IRIS_LIVE */
/* PURPOSE: To configure the CA componets pids in remux device */
#if defined (IRIS_LIVE) || defined (FEATURE_DAI_SDK)
#define CA_PID_TYPE_EMM         (0xE0)
#define CA_PID_TYPE_AUDIO_ECM   (0xE1)
#define CA_PID_TYPE_VIDEO_ECM   (0xE2)
#endif /* defined (IRIS_LIVE) || defined (FEATURE_DAI_SDK) */
/* END_IRIS_LIVE */

/***************************************************************
    CONTEXT TO ACCESS PMT (RECORDED OR FROM REAL TS)
***************************************************************/

typedef struct xc_pmt_table_access
{
    STATUS (*Lock)(XCONNECTION xconnection, UBYTE **pmt, DB_ACCESS_CONTROL * pmt_access_ctrol, USHORT service_id);
    void (*Unlock)(XCONNECTION xconnection, DB_ACCESS_CONTROL * pmt_access_ctrol);
} XC_PMT_TABLE_ACCESS;

typedef enum {
    CLIENT_PSC,                     /* PSC is the client */
    CLIENT_VOD_PLAYER,              /* IP is the clinet */
    CLIENT_SERVICE_GROUP_DISCOVERY, /* Service Group Discovery */
    CLIENT_MHC,
    CLIENT_HTTP_PLAYER,             /* HTTP Player is the client */
    CLIENT_SVM_XCON_RESMON,         /* SERVMON RESMON acts as observer for all xcons */
    CLIENT_DAI_SCD                  /* For DAI-SDK client to create SCD xcon */
}HNDLER_CLIENT_ID;

typedef struct Notify_Handlers{
    XSTATUS (*xconn_notify_connected)(ULONG xconn,XCONN_CONNECT_RESULT reason);
    XSTATUS (*xconn_notify_running)(ULONG xconn,XCONN_RUN_RESULT reason);
    XSTATUS (*xconn_notify_stopped)(ULONG xconn,XCONN_STOP_RESULT reason);
    XSTATUS (*xconn_notify_disconnected)(ULONG xconn,XCONN_DISCONNECT_RESULT reason);
    XSTATUS (*xconn_notify_EOF)(ULONG xconn,XEOF_POSITION begin_or_end);
    XSTATUS (*xconn_notify_speed)(ULONG xconn,XLONG speed,XULONG requst_tag);
    XSTATUS (*xconn_notify_position)(ULONG xconn,XDURATION pos_milli,XULONG requst_tag);
    XSTATUS (*xconn_notify_duration)(ULONG xconn,XDURATION duration_milli,XULONG requst_tag);
    XSTATUS (*xconn_notify_video_profile_change)(ULONG xconn, ULONG horizontal_res, ULONG vertical_res, ULONG bitrate, BOOLEAN is_interlaced);
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For SCD service change notification is required for zapper platforms */    
    void    (*xconn_notify_service_change) (XCONNECTION connection,
                                            UBYTE       service_change_status,
                                            XCONNTYPE   conn_type);
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
    /* NOTE:: In future for any new event, it will go through by this generic xconn_notify handler
       instead of creating new xconn_notify handler for each new event.
    */
    XSTATUS (*xconn_notify_generic_event_handler)(ULONG xconn, void *event_payload);
}CLIENT_HANDLER_LIST;

typedef struct Notification_handlers {
    HNDLER_CLIENT_ID    tag;                /* Indicates the Clinet ID  */
    CLIENT_HANDLER_LIST xconn_notify_handler;
    /* function pointers assigned by relevant consumer initialisation */
} NOTIFICATION_HANDLER_LIST;

#ifdef ENABLE_MHC_SUPPORT
#define MHC_CLIENT                   1
#define NUM_DEFAULT_CLIENTS          (1 + MHC_CLIENT)

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
#define XC_MAX_NOTIFICATION_HANDLERS 3
#else
#define XC_MAX_NOTIFICATION_HANDLERS 2
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

typedef struct Notification_clients {
    UBYTE                      num_clients;
    NOTIFICATION_HANDLER_LIST  hndlr_list[XC_MAX_NOTIFICATION_HANDLERS];
} NOTIFICATION_CLIENT_LIST;

#endif
/****************************************************************
 * Function prototypes for accessing some Xconnections parameters
 ***************************************************************/

STATUS XCGetDvbEventRef(XCONNECTION xconnection, DVB_EVENT_REF *dvb_event_ref);
XCONNECTION XCGetLiveXconnectionValue(void);
STATUS XCGetPmtContext(XCONNECTION xconnection, XC_PMT_TABLE_ACCESS *pmt_context);
STATUS XCGetLiveServiceAndStatus(SERVICE_REF *service, SERVICE_STATUS *status);
STATUS XCGetXconnType(XCONNECTION xconn, XCONNTYPE * xconn_type);
ULONG GetFrontEndID(XCONNECTION xconnection);
XCONNECTION XCGetDecXconnection(void);
STATUS XCSetDvbEventId(XCONNECTION xconnection, USHORT event_id);

void XCInitXConnSemaphore(void);  /* function to initialise the xconnection semaphore    */

/* called from dld task */
void StopRecXConnections(void);

/***************************************************************
 * Other prototypes XTV support
 **************************************************************/
void InitialiseTriggerArray(void);
void XcTriggerArrayTidy(XCONNECTION xconnection);
void ConvertXLocatorToDVB(const XLOCATOR_EVENT *event_ref, DVB_EVENT_REF *dvb_event_ref);
void ConvertDVBtoXLocator(DVB_EVENT_REF *dvb_event_ref, XLOCATOR_EVENT *event_ref);

/* PMT Semaphore functions */
void InitPMTSemaphore(void);
STATUS PendPMTSemaphore(USHORT timeout);
void PostPMTSemaphore(void);
STATUS XCGetCurrentTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref);

#ifdef ENABLE_MHC_SUPPORT
extern const CLIENT_HANDLER_LIST Client_MHC;
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
extern const CLIENT_HANDLER_LIST Client_SVM_XCON_RESMON;
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
#endif

#ifdef ENABLE_MHC_SUPPORT
XSTATUS CORE_CONN_Configure ( XCONNID       conn_id,
                            const XLOCATOR      *src_cfg,
                            const XLOCATOR      *dest_cfg,
                                  XCONNECTION   *new_connection,
                                  XCONNECTION   existing_connection,
                                  XRESOURCE_TYPE resource_to_share,
                                  NOTIFICATION_CLIENT_LIST *client_list);

#else

XSTATUS CORE_CONN_Configure ( XCONNID       conn_id,
                            const XLOCATOR      *src_cfg,
                            const XLOCATOR      *dest_cfg,
                                  XCONNECTION   *new_connection,
                                  XCONNECTION   existing_connection,
                                  XRESOURCE_TYPE resource_to_share,
                                  NOTIFICATION_HANDLER_LIST *handler_list);

#endif

XSTATUS CORE_CONN_Free(XCONNECTION xconnection);

STATUS XCGetDeliveryDesc(XCONNECTION xconnection, DELIVERY_DESC *delivery);

STATUS XCGetConsumerLocatorTag(XCONNECTION xconnection, UBYTE *cons_locator_tag );

STATUS XCDestroyNullConsumer(void);
STATUS TuneNextLinkageDesc(XCONNECTION xconnection);  /* Service Group Discovery */

STATUS CORE_SelectAVService(XCONNECTION xconnection, XLOCATOR *src_cfg);
STATUS ClearRecXconnection(XCONNECTION xconnection);
STATUS ClearStreamingXconnection(XCONNECTION xconnection);
STATUS XCGetXconnOfServiceByType (XCONNECTION *xconnection,  SERVICE_REF* serv_ref, XCONNTYPE xconn_type);
STATUS GetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE* pmt_version);
STATUS SetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE pmt_version);
STATUS SetRecXconnection(XCONNECTION xconnection);
STATUS SetStreamingXconnection(XCONNECTION xconnection);
STATUS XCGetServiceRef(XCONNECTION xconnection, SERVICE_REF *serv_ref);
BOOLEAN XCIsXconnPendingorMore(XCONNECTION xconnection);
BOOLEAN XCIsXconnRunning(XCONNECTION xconnection);
/* GET - IP  CQ1134276 */
STATUS ConstructDeliveryDescriptor(IP_DELIVERY_DESC_EX *this_delivery,DELIVERY_DESC *delivery);



#ifdef STORE_EITPF_DURING_RECORD
STATUS GetRecEitPfVersionByXconnection(XCONNECTION xconnection, UBYTE* version);
STATUS SetRecEitPfVersionByXconnection(XCONNECTION xconnection, UBYTE version);
STATUS GetRecEitPfTagByXconnection(XCONNECTION xconnection, void** tag );
STATUS SetRecEitPfTagByXconnection(XCONNECTION xconnection, void* tag );
BOOLEAN IsXconnValidForEitPfStore( XCONNECTION xconnection );
#endif
STATUS SaveRecMetaDataToDisk( XCONNECTION xconnection );
STATUS GetRecPmtTagByXconnection(XCONNECTION xconnection, void** tag );
STATUS SetRecPmtTagByXconnection(XCONNECTION xconnection, void* tag );
STATUS UpdateRecMetadataCopyFlag(XCONNECTION xconnection, BOOLEAN metadata_copy_flag);

STATUS XCNWGetCaProcessingStatus(XCONNECTION xconnection, BOOLEAN * request_control_word_status);

/*******************************************************************************
 *
 *  Function Name : XCCheckAndDestroyNullConsumer
 *  Description   : Destroys NULL consumer
 *
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       : OK if NULL consumer is present and destroyed the same
 *                : This function only tells DBMAN about NULL consumer
 *                  destruction
 *
 ******************************************************************************/
STATUS XCCheckAndDestroyNullConsumer(USHORT frontends_registered);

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
STATUS XCNotifyNullConsumerStatus(void);

#ifdef ENABLE_XTV_SUPPORT
/*******************************************************************************
 *
 *  Function Name : XCGetPurchaseDataBundleOnEventBoundary
 *  Description   : Put a request for FECM in the stream if the event reference has changed.
 *                  Also change the current event_id to new event_id got from EITPF.
 *
 *  Parameters    :
 *            XCONNECTION xconnection, SERVICE_REF *service_ref
 *  Changes       :
 *            None
 *  Returns       :
 *            OK
 *
 ******************************************************************************/
STATUS XCGetPurchaseDataBundleOnEventBoundary(XCONNECTION xconnection, SERVICE_REF *service_ref);
#endif

/****************************************************************************
*
*  Function Name : GetXconnIdForAbrVod
*  Description   : Returns xconn id used for ABR vod
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
XCONNID GetXconnIdForAbrVod(void);

/****************************************************************************
*
*  Function Name : XCIsCaHoleJumpRequired
*  Description   : checks whether ca jump is needed or not
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
BOOLEAN XCIsCaHoleJumpRequired(XCONNECTION xconnection);


XCONNID GetXconnIdForStreamFromVerticalDevice(void);


#ifdef FEATURE_GENIE_SUPPORT
STATUS XCGetXconnDetailsById(XCONNECTION xconn, XCONN_DETAILS *xconn_details);
STATUS XCGetRecordXconnIdByServRef(SERVICE_REF *serv_ref, XCONNECTION *xconn);
#endif /* FEATURE_GENIE_SUPPORT */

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
STATUS XCGetXconnFrontEndTypeByServiceRef(const SERVICE_REF *service_ref, USHORT *front_end_type);

BOOLEAN IsNullConsumerPresent(void);

void UpdateNullConsumerWithRegisteredTS(void);
STATUS XCCheckForNullConsumerCreation( XCONNECTION *reference_xconnection );

BOOLEAN IsTuningMonitoringInProgress(void);

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
STATUS ActionReConfigResForExistingXcon(void *payload);
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

#if defined (CORE_XCONN_LEVEL3_DBG) && defined (PRINTF_SUPPORTED)
void XCXconnStatusDebug(void);
#endif

#ifdef ENABLE_HOME_TS_UPDATE
STATUS GetAlternateNullConsumerDescriptor( DELIVERY_DESC *delivery, TRANSPORT_REF *transport_ref);
#endif /* ENABLE_HOME_TS_UPDATE */

#if defined(FEATURE_DAI_SDK)
BOOLEAN XCIsLiveXConnection (XCONNECTION xconnection);
BOOLEAN XCIsLiveSubstitutionAvailable (XCONNECTION xconnection);
STATUS XCSetLiveSubstitutionAvailableStatus (XCONNECTION xconnection, BOOLEAN isLiveSubstAvailable);
#endif /* defined(FEATURE_DAI_SDK) */

#ifdef FEATURE_DAI_SDK
STATUS XCONN_ControlCASystem (XCONNECTION xconnection, BOOLEAN to_enable);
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
BOOLEAN XCIsNWFilePlaybackXConnection (XCONNECTION xconnection);

#endif /* XCONN_H */

#ifdef FEATURE_DEBUG_DIAGNOSTICS

#define XCONN_DEBUG_DETAILS_MAX         4
#define XCONN_DEBUG_DETAILS_LIVE        0
#define XCONN_DEBUG_DETAILS_SI         (XCONN_DEBUG_DETAILS_MAX - 1)
#define XCONN_DEBUG_DETAILS_MAX_LENGTH              75
#define XCONN_DEBUG_DETAILS_XCONN_TYPE_LENGTH       25
#define XCONN_DEBUG_DETAILS_FRONTEND_TYPE_LENGTH    25
#define XCONN_DEBUG_DETAILS_DEL_INFO_LENGTH         50
#define XCONN_DEBUG_DETAILS_LOCK_STATUS_LENGTH      25
#define XCONN_DEBUG_DETAILS_RB_FILE_NAME_SUB_STRING    "RB"

STATUS FetchMediaConnDiagnosticInfo(UBYTE * buf,USHORT buffer_size);
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

