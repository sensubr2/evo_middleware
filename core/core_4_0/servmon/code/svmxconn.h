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
*  File Name           :  svmxconn.h
*  Author              :  Anxo Cerqueiro
*  Originated          :  23-10-01
*
*  Description         :  Structures, prototypes, etc, related to xconnections
*                         but internal to Service monitor. xconn.h has the
*                         definitions shared with the rest of the core.
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.31  $$Author:   Karthickr  $$Date:   Apr 23 2007 19:30:16  $
******************************************************************************/
#ifndef SVMXCONN_HEADER
#define SVMXCONN_HEADER

/***************************************************************
 * Labels related to xconnection management
 **************************************************************/

/* Returned values (STATUS) defined to manage xconnections and resources  */
#define NO_RESOURCE_AVAILABLE        0xe000
#define CONNECTION_NOT_POSSIBLE        0xe001
#define PENDING_CONN_ESTABLISHED    0xe002
#define CANNOT_BE_PENDING            0xe003

/* Max number of xconnection which can share a resource */
#ifndef MAX_SHARING_TUNER_XCONNECTIONS
#define MAX_XCONN_SHARING_PRODUCER    3
#else
#define MAX_XCONN_SHARING_PRODUCER    MAX_SHARING_TUNER_XCONNECTIONS
#endif

#if defined (ENABLE_MEDIA_GATEWAY) && defined (MAX_SHARING_TUNER_XCONNECTIONS) && defined (ENABLE_DEMUX_SHARING)
#define MAX_XCONN_SHARING_DEMUX    MAX_SHARING_TUNER_XCONNECTIONS
#else
#define MAX_XCONN_SHARING_DEMUX    3
#endif /* !(defined (ENABLE_MEDIA_GATEWAY) && defined (MAX_SHARING_TUNER_XCONNECTIONS) && defined (ENABLE_DEMUX_SHARING))*/

/* Index used when the resource cannot be shared */
#define NOT_SHARED_INDEX            0

/*CQ1711321- changed MAX_ELEMENTARY_PID_LIST_TO_CASM to 11 from 50 as there is some limitation in RASP device
 and dont forget to change the  MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE whenever MAX_ELEMENTARY_PID_LIST_TO_CASM is getting changed */
/* Max number of PIDs to be notified to CASM to be decripted */
#define MAX_ELEMENTARY_PID_LIST_TO_CASM 11/* 10 + 1 for null termination */

/*CQ1504154 - Reservation of ES PID for BDL during recording and allowing of more than 32 ES PIDS for recording*/
#define MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE ((MAX_ELEMENTARY_PID_LIST_TO_CASM / (sizeof(ULONG) * 8)) + 1) /* 1 - (((MAX_ELEMENTARY_PID_LIST_TO_CASM) % (sizeof(ULONG) * 8))? 1: 0)*/

/* Max number of timers configured by Service Monitor: 7modules + 2frontends + 1signal loss added*/
#define MAX_TIMERS_SVM                11

/* Null consumer will have always the same xconnection number */
#define NULL_CONSUMER_XCONNECTION    STARTUP_XCONNECTION
#define NULL_XCONN_ID               0

/* Timer constant for signal quality events */
#define HALF_SECOND                  20 /* 20 * 10ms clock ticks = 0.2 seconds */
#define TIMEOUT_IMMEDIATE            1
#define NOT_USED                     0

/***************************************************************
    TIMER DEFINITIONS
***************************************************************/

typedef struct svm_timer
{
   XCONNECTION xconnection;
   ULONG timer_id;
   BOOLEAN in_use;
}SVM_TIMER;


/***************************************************************
    SERVICE STATE-MACHINE AND PMT MANAGEMENT
***************************************************************/

typedef enum
{
    NOT_RUNNING_SERVICE,
    WAITING_ES_PIDS,
    RUNNING_ES_PIDS,
    SERV_CTRL_INVALID_TS,
    MISMATCHED_TS_ID_IN_PAT,
    DELIVERY_NOT_FOUND_IN_NIT,
    SERV_CTRL_PAT_TIME_OUT,
    SERV_CTRL_PMT_TIME_OUT,
    SERV_CTRL_PMT_PID_NOT_FOUND
} SERVICE_CONTROL_STATUS;

typedef enum _service_status_mask_
{
    SERVICE_STATUS_MASK_NONE = 0X00U,
    SERVICE_STATUS_MASK_PENDING_VALIDATION = 0X01U,
    SERVICE_STATUS_MASK_SERVICE_VALID = 0X02U,
    SERVICE_STATUS_MASK_PMT_SERVICE_ENABLED = 0X04U,
    SERVICE_STATUS_MASK_PMT_UPDATE = 0X08U,
    SERVICE_STATUS_MASK_END
}SERVICE_STATUS_MASK;

#define SET_SERVICE_STATUS_MASK_BIT(value, mask)     (value |= mask)
#define CLEAR_SERVICE_STATUS_MASK_BIT(value, mask)   (value = (SERVICE_STATUS_MASK)((ULONG)value & (~((ULONG)mask))))
#define CHECK_SERVICE_STATUS_MASK_BIT(value, mask)   (((ULONG)value) & ((ULONG)mask))

typedef struct
{
    SERVICE_CONTROL_STATUS    control_status;            /* used by servctrl */
    SERVICE_STATUS            status;                    /* used by svmmain */
    SERVICE_STATUS_MASK       serv_status_mask;          /* Service status mask for Pending validation,
                                                            service validity, PMT service enabled and PMT update */
    HANDLE                    pmt_handle;                /* used by servctrl */
    /* used by svmmain if the status is ss_service_unavailable */
    SERVICE_STATUS_ADDITIONAL_INFO serv_status_additional_info;
} SERVICE_STATE_INFO;


/***************************************************************
    PRODUCER EVENT BUFFER DEFINITION
***************************************************************/

#define PRODUCER_MAX_INIT_EVENTS    3

#define INDEX_NEW_TRANSPORT_STREAM    0
#define INDEX_NEW_TS_STATUS            1
#define INDEX_SERVICE_STATUS        2

#define INDEX_DBM_NEW_PLAYBACK_PMT    0
#define INDEX_SVM_NEW_PLAYBACK_PMT    1

typedef union
{
    DBM_PL_NEW_TRANSPORT_STREAM    new_ts;
    DBM_PL_NEW_TS_STATUS        new_ts_status;
    PL_SERVICE_STATUS            service_status;
} FRONTEND_PAYLOAD;

typedef union
{
    DBM_PL_NEW_PLAYBACK_PMT        dbm_play_pmt;
    SVM_PL_NEW_PLAYBACK_PMT        svm_play_pmt;
} FILE_PRODUCER_PAYLOAD;

typedef struct
{
    ULONG     msg_ev;
    UBYTE    payload_size;
    OS_EVENT *pevent;
    UBYTE    source_id;
    UBYTE    dest_id;
    USHORT    delay;
    USHORT    attempts;
    union    PRODUCER_PAYLOADS
    {
        FRONTEND_PAYLOAD             frontend;
        FILE_PRODUCER_PAYLOAD        file;
    } payload;
} EVENT_PRODUCER_INTIALISED;


/***************************************************************
    CONSUMER AND PRODUCER DEFINITIONS
***************************************************************/
typedef struct conn_path
{
    DEVICE_NO producer_no;
    DEVICE_NO demux_no;
    DEVICE_NO cons_no;
}CONN_PATH;

/*!
 *  @brief Device State enum
 */
typedef enum CORE_DEVICE_STATE
{
  DEVICE_UNALLOCATED,
  DEVICE_CONFIGURED,
  DEVICE_ALLOCATED,
  DEVICE_NOT_IN_USE
} CORE_DEVICE_STATE;

/*!
 *  @brief Device Type enum
 */
typedef enum core_device_type
{
    DEVICE_TYPE_TUNER,
    DEVICE_TYPE_PLUGGABLE_TUNER,
    DEVICE_TYPE_DEMUX,
    DEVICE_TYPE_DECODER,
    DEVICE_TYPE_NW_PRODUCER,
    DEVICE_TYPE_FILE,
    DEVICE_TYPE_NULL_CONSUMER,
    DEVICE_TYPE_TRANSCODER,
    DEVICE_TYPE_NETWORK_CONSUMER,
    DEVICE_TYPE_DUMMY_CONSUMER,
    DEVICE_TYPE_PESFILTER_CONSUMER,
    DEVICE_TYPE_INVALID = 0xFFFF
} CORE_DEVICE_TYPE;

/*!
 *  @brief Device structure
 */
typedef struct core_device_class
{
  CORE_DEVICE_TYPE      dev_type;
  ULONG                 dev_sub_type;
  ULONG                 dev_capability;
  DEVICE_NO             dev_no;
  CORE_DEVICE_STATE     dev_state;
} CORE_DEVICE_CLASS;


/*!
 *  @brief demux link structure.
 */
typedef struct xc_demux_link
{
  CORE_DEVICE_CLASS    *prod_devices[MAX_PRODUCERS]; // MAX_NUM_OF_PRODUCER == RF_FE + NW_FE + FP?
  CORE_DEVICE_CLASS    *cons_devices[MAX_CONSUMERS]; // MAX_NUM_OF_CONSUMER == DEC + NC + FC?
} XC_DEMUX_LINK;

typedef enum
{
    PROP_DEV_NO,
    PROP_DEV_TYPE,
    PROP_DEV_STATE
}DEVICE_PROPERTY;

/* Possible state in producer and consumer state machine */
typedef enum {
    RES_UNALLOCATED,    /* Resource free */
    RES_CONFIGURED,        /* Resource initialised by a pending xconnection */
    RES_ALLOCATED        /* Resource initialised and assigned to an active xconnection */
} RES_AVAILABILITY;


typedef enum
{
    RESOURCE_NOT_PRESENT=0,
    RESOURCE_AVAILABLE,
    RESOURCE_ALLOCATED
}RESOURCE_STATE;


/* CQ1503249 */
/* Possible states of producer */
typedef enum {
    PROD_CONFIGURED,
    PROD_NOT_CONFIGURED
} PROD_CONFIGURE_STATE;

typedef struct xc_producer
{
    CORE_DEVICE_CLASS       prod_device;    /* the device number of the producer */
    PRODUCER_DEV_TYPE       selected_fe;
    struct core_connection  *pcc[MAX_XCONN_SHARING_PRODUCER];/* back-pointer array to the CORE_CONNECTIONs which are using this producer*/
    TABLE_PARAM table_param;/* CQ1291112 :table_param contains table set which is used in scheduling tables */
    STATUS  (*config_before_demux_init)(struct xc_producer *,
           UBYTE xconn_index);
    STATUS  (*config_after_demux_init)(struct xc_producer *,
            UBYTE xconn_index);
    void    (*end)(struct xc_producer *, UBYTE xconn_index);
    PROD_CONFIGURE_STATE prod_configure_state[MAX_XCONN_SHARING_PRODUCER]; /* CQ1503249 */
} XC_PRODUCER;

typedef struct xc_consumer
{
    CORE_DEVICE_CLASS          cons_device;    /* the device number of the consumer */
    struct core_connection    *pcc;
    int    (*ca_enable_service)(TAG connection,
           TAG shared_xconnection, const SERVICE_REF
          *service_ref, USHORT elementary_pids[]);
} XC_CONSUMER;

/*!
 *  @brief demux info structure.
 */

typedef struct xc_demux
{
	CORE_DEVICE_CLASS          		demux_device;
  	struct core_connection          *pcc[MAX_XCONN_SHARING_DEMUX];
  	UBYTE                           num_data_filters;
  	UBYTE                           num_section_filters;
#ifdef FEATURE_SWESP
  	UBYTE                           shared_decoder_support;
#elif defined (FEATURE_SWTSP) || defined (FEATURE_DAI_SDK_SWTSP)
    UBYTE                           reserved_for_live_via_swtsp;
#endif
  	USHORT                          pcr_pid;
  	BOOLEAN                         pcr_recovery_enabled;
  	ULONG                           input_buffer_size;
  	BOOLEAN                         clear_pid_supported;
  	BOOLEAN                         clearing_pid_required;
  	XC_DEMUX_LINK                   demux_link;
}XC_DEMUX;

/*!
 *  @brief file consumer structure.
 */

typedef struct xc_file_consumer{
    XC_CONSUMER         cons;
    TAG                 tag;    /* Fixed position. See XC_NULL_CONSUMER */
    UBYTE               file_name[MAX_EVENT_FILE_NAME];
    USHORT              elementary_pid_list[MAX_ELEMENTARY_PID_LIST_TO_CASM];
    ULONG               es_ca_not_authorised[MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE];   /* bit field: 1 -> not authorised */
    UBYTE               video_recorded;
    BOOLEAN             drm_protected; /*whether file is drm protected or not*/
} XC_FILE_CONSUMER;

/* File producer */
typedef struct xc_file_producer{
    XC_PRODUCER         prod;
    UBYTE               file_name[MAX_EVENT_FILE_NAME];
    BOOLEAN             drm_protected; /*whether file is drm protected or not*/
} XC_FILE_PRODUCER;

/*!
 *  @brief producer class function_ptr structure.
 */

typedef struct producer_class
{
  void    (*allocate)(struct xc_producer *);
  STATUS  (*xconn_run)(struct xc_producer *, UBYTE xconn_index);
  STATUS  (*xconn_stop)(struct xc_producer *);
  STATUS  (*lock_pmt)(XCONNECTION xconnection, UBYTE **pmt,
           DB_ACCESS_CONTROL * pmt_access_ctrol, USHORT
           service_id);
  void    (*unlock_pmt)(XCONNECTION xconnection,
          DB_ACCESS_CONTROL * pmt_access_ctrol);
  void    (*file_error)(struct xc_file_producer *,FILE_STATUS);
  void    (*xconn_error)(struct xc_producer *,FILE_STATUS); /* error handler for all producer types for errors reported via HDISHIM_EV_ERROR_XT*/
  STATUS  (*PMT_Processed)(void* pcc);
  NWF_PLAYBACK_TYPE (*GetProducerSubtype)(void *pprod);
} PRODUCER_CLASS;

/*!
 *  @brief consumer class function ptr structure.
 */
typedef struct consumer_class
{
  STATUS (*config)(struct xc_consumer *);
  void   (*allocate)(struct xc_consumer *);
  void   (*cons_notify_new_pmt)(struct xc_consumer *);
  STATUS (*xconn_run)(struct xc_consumer *);
  STATUS (*xconn_stop)(struct xc_consumer *);
  STATUS (*ca_run)(struct xc_consumer *, USHORT elementary_pid);
  STATUS (*ca_stop)(struct xc_consumer *, USHORT elementary_pid);
  void   (*end)(struct xc_consumer *);
  STATUS (*get_comp_info)(struct xc_consumer *,
          MW_XSTREAM_TYPE psc_stream_type,
          COMPONENT_STATUS *comp_status, USHORT *pid);
  void   (*file_error)(struct xc_file_consumer *,FILE_STATUS);
  void   (*xconn_error)(struct xc_consumer *,FILE_STATUS);/* error handler for all consumer types for errors reported via HDISHIM_EV_ERROR_XT*/
} CONSUMER_CLASS;

/*!
 *  @brief demux class function ptr structure.
 */
typedef struct demux_class
{
  STATUS (*config)(struct xc_demux*, UBYTE xconn_index);
  STATUS (*end)(struct xc_demux*, UBYTE xconn_index);
} DEMUX_CLASS;

/***************************************************************
    CORE-CONNECTION DEFINITIONS
***************************************************************/

typedef enum{
    XC_AVAILABLE,    /* xconnection is not being used */
    XC_ALLOCATED,    /* structure is allocated to be configured later */
    XC_PENDING,        /* xconnection is pending on some resources, partially configured */
    XC_CONFIGURED,    /* xconnection is totally configured, waiting for the first PMT */
    XC_ESTABLISHED,    /* xconnection is ready to be run (PMT has arrived) */
    XC_WAITING_CA,    /* xconnection is running but waiting for the CA permit */
    XC_RUNNING        /* CA has allowed this xconnection to be running */
} XC_STATE_MACHINE;

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
typedef enum{
    XC_RECONFIG_AVAILABLE,              /* xconn reconfig is not initiated */
    XC_RECONFIG_TRIGGERED,              /* xconn reconfig is triggered */
    XC_RECONFIG_CONFIGURED,              /* xconn reconfig is configured */
    XC_RECONFIG_CURRENTLY_NOT_ALLOWED    /* xconn reconfig is not possible as same xconn is used for some other purpose due to which it cannot be freed now*/
} XC_RECONFIG_STATE_MACHINE;
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

typedef enum xconn_handle_status
{
    XC_HANDLE_OK = 0x00,
    XC_HANDLE_NOT_IMPLEMENTED = 0x00,
    XC_HANDLE_MISMATCH = 0x01,
    XC_HANDLE_INVALID_XCONN = 0x02
} XCONN_HANDLE_STATUS;

/* The core's main data structure for storing connection information */
typedef struct core_connection {
    XCONNECTION            xconnection;    /* the value of xconnnection stored in this slot */
    XCONNECTION            existing_xconnection;    /* the value of xconnnection where resources
                                                    shared along with this connection slot */
    XC_STATE_MACHINE       state;          /* state of xconnection structure */
    XCONNTYPE              conn_type;      /* xconnection type */
    XCONNID                conn_id;        /* xconnection id from PSC */
    XLOCATOR               src_cfg;        /* source xlocator to configure xconnection */
    XLOCATOR               dest_cfg;       /* destination xlocator to configure xconnection */
    XC_PRODUCER            *pprod;         /* pointer to producer device data */
    XC_DEMUX               *pdemux;        /* pointer to demux used to connect prod and cons */
    XC_CONSUMER            *pcons;         /* pointer to consumer device data */
    /* Buffer to store events if the producer is assigned to a pending xconn */
    EVENT_PRODUCER_INTIALISED    event_buffer[PRODUCER_MAX_INIT_EVENTS];
    SERVICE_STATE_INFO     service_state;  /* Service state-machines and pmt management */
    /* notify_psc was previously treated as a BOOLEAN but is now being used as a bit-field */
    UBYTE                   notify_client;     /* bit 0 - notifications must be sent to PSC */
                                        /* bit 1 - NotifyConnected(tune error) already sent */
	UBYTE       ip_strm_info_indx;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
    XC_RECONFIG_STATE_MACHINE is_xcon_reconfig;
    PRODUCER_DEV_TYPE xc_reconfig_prod_dev_type;
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
#ifdef HANDLE_PMT_UPDATE_DURING_RECORD
    BOOLEAN stopped_internally;     /* The purpose of this variable is to maintain if this xconnection
                                     * was stopped internally. It is used only for recording xconnections.
                                     * Refer to function to XCFileConsumerNotifyNewPmt() to know the usage.
                                     */
#endif
#ifdef ENABLE_PVR_WITH_DRM
    BOOLEAN drm_licenseinfo_set;     /* For playback xconnection and passthrough to vertical device,
                                     the purpose of this variable is to maintain if drm license identifier was set to MS for this xconnection
                                     For record xconnection,
                                     the purpose of this variable is to maintain if license info has been set to catalog for a file*/
#endif


#ifdef ENABLE_MHC_SUPPORT
    NOTIFICATION_CLIENT_LIST  client_list; /*More than one client can be handled*/
#else
    /* Need to add handlers */
    NOTIFICATION_HANDLER_LIST notification_functions;
#endif
    /*CQ1291112: table param contains the table set which is used in
     scheduling and descheduling tables */
    TABLE_PARAM table_param;
    /*As of now this handle is used for only sat front end only*/
    XCONNECTION_HANDLE xconn_handle;

#if defined (FEATURE_DAI_SDK)
    BOOLEAN isLiveSubstAvailable;   /* It will be set only for Live xcon to identify it is DAI enabled or not */
#endif /* defined(FEATURE_DAI_SDK) */

    /* Below fields were moved from XC_PRODUCER and XC_FRONTEND_PRODUCER since we now
       support frontend sharing for different services on same transport stream in the
       case of single tuner zapper STBs. So service_id and event_id will not be common
       for all the xconnections sharing a frontend */
    USHORT tuned_service_id;
    USHORT program_event_id;

    /* This flag is used by SVM_XCON_RESMON to identify xconnections which are
       expected to be released shortly (eg) current LIVE when new LIVE starts */
    BOOLEAN expected_to_release;

    /* This variable being set to another valid xconn (not XCONNECTION_INVALID)
     * indicates that this xconn is waiting for that other xconn to move out of
     * PENDING state either to CONFIGURED or DESTROYED */
    XCONNECTION xconn_delaying_config;

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
#ifdef ENABLE_PMT_CACHING_SUPPORT
    /* This flag is used to avoid multiple triggers of XCFrontendSelectService while tuning and Channel Zaps */
    BOOLEAN config_service_requested;
#endif
/* END_IRIS_LIVE_PMT_CACHE */

#ifdef ENABLE_USBCAM_SUPPORT
    /* This is the demux device number required for the usb cam xconn live viewing */
    DEVICE_NO dev_no_usbcam;
#endif
} CORE_CONNECTION;

/* Iterator structure for iterating through current xconnections list */
typedef struct _SVM_XCON_LIST_ITERATOR
{
    USHORT xcon_slot_index;   /* current array index in xc_core_connections */
} SVM_XCON_LIST_ITERATOR;


/***************************************************************
 * Function prototypes for managing Xconnections
 **************************************************************/
STATUS APIGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type);

void XCInitXConnectionsAndTimers(void);

STATUS XCGetCoreConnection(XCONNECTION xconnection, CORE_CONNECTION **pccon);
void XCListGetIterator(SVM_XCON_LIST_ITERATOR *p_iter);
CORE_CONNECTION* XCListIteratorGetNext(SVM_XCON_LIST_ITERATOR *p_iter);

STATUS XCGetLock(void);
STATUS XCFreeLock(void);

STATUS XCRequestConfigureXConnection(XCONNTYPE conn_type, XCONNID conn_id,
        const XLOCATOR *src_cnf, const XLOCATOR *dest_cnf, XCONNECTION *xconnection,
        XCONNECTION existing_xconnection);
STATUS XCIsValid(XCONNECTION xconnection, XC_STATE_MACHINE *state);
STATUS XCGetCoreConnDemux(DEVICE_NO demux_device, CORE_CONNECTION **pccon);
#ifdef ENABLE_SUBT_SUPPORT
STATUS XCGetSubtitleLang(XCONNECTION xconnection, LANG_PREF *preference, ISO639 *lang);
#endif /* ENABLE_SUBT_SUPPORT */
STATUS XCGetAudioLang(XCONNECTION xconnection, LANG_PREF *preference, ISO639 *lang);
STATUS XCGetAudioType(XCONNECTION xconnection, USHORT *audio_type);
STATUS XCCheckNullConsumer(XCONNECTION *reference_xconnection);
XCONNECTION XCGetXConnectionGlobalSiTables (XCONNECTION xconn_destroyed);
XCONNECTION XCGetDefaultDecoderXconnection(void);
XCONNECTION XCGetAudioDecoderXconnection(void);
STATUS XCGetCurrentServiceRef(XCONNECTION xconnection, SERVICE_REF *present_service);
USHORT XCGetServiceId(CORE_CONNECTION *pcc);
USHORT XCGetEventId(CORE_CONNECTION *pcc);
STATUS XCIsVideoRunning (BOOLEAN *video_running);
STATUS XCGetComponentStatus (COMPONENT_TYPE component_type, XCONNECTION xconnection,
                             COMPONENT_STATUS *component_status);
STATUS XCChangeToXconnType(XCONNID xconn_id, XCONNTYPE * xconn_type, XLOCATOR *src_cfg);
STATUS XCGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type);
STATUS ActionTuningMonitoring(void *payload);
STATUS ActionEndTuningMonitoring(void *payload);
STATUS XCCheckTunerUsed(DEVICE_NO tuner_no,  XCONNECTION *xconnection);
STATUS XCCheckFrontEndUsed(PRODUCER_DEV_TYPE  prod_type,DEVICE_NO tuner_no, XCONNECTION *xconnection);
STATUS XCEndTuningMonitoringXconn(XCONNECTION xconnection);
STATUS XCSendEventFromProducer(XCONNECTION xconnection,
        void *payload, UBYTE payload_size,
        OS_EVENT *pevent,
        UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
        USHORT delay, USHORT attempts);
STATUS XCStopXconnection(CORE_CONNECTION *pcc, XC_STATE_MACHINE xc_state);
STATUS XCGetCoreConnectionByPmtHandle(HANDLE handle, CORE_CONNECTION **pcc);
STATUS XCCheckFrontEndAndCreateNullConsumer(DELIVERY_DESC *new_descriptor);
#ifdef IP_CMDC_SI_CLIENT
STATUS XCCheckFrontEndAndCreateNullConsumerIPProd(DELIVERY_DESC *new_descriptor);
#endif

STATUS ActionPatAcquired(void *payload);
/* Used when we do a forced Dld */
STATUS ActionStopRecXConnections(void *payload);

BOOLEAN XCIsProducerConfigured(XC_PRODUCER *pprod);
BOOLEAN XCCheckForNullConsumerCreationWithLNBNo(DEVICE_NO prod_no);
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
BOOLEAN XCIsXconnProdOnReqFE(XCONNECTION xconnection,PRODUCER_DEV_TYPE xconn_prod_type);
#endif

/* Function to get Transponder Reference Details */
STATUS APIGetCurrentTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref);

/***************************************************************
 * Function prototypes for process EVENTS generated by 048 functions
 **************************************************************/

STATUS ActionCreateXConnection(void *payload);
STATUS ActionRunXConnection(void *payload);
STATUS ActionStopXConnection(void *payload);
STATUS ActionNotifyXConnStatus(void * payload);
STATUS ActionFreeXConnection(void *payload);
STATUS ActionCheckPendingXConnections(void *payload);
STATUS ActionNewNit(void *payload);

STATUS XCQueryStreamComponent(XCONNECTION xconnection,
                              XSTREAM_TYPE psc_stream_type,
                              COMPONENT_STATUS *comp_status,
                              USHORT *pid);

STATUS XCGetStreamComponentInfo(XCONNECTION               xconnection,
                                MW_STREAM_COMPONENT_REF   *pComponent_ref,
                                XSTREAM_COMPONENT_INFO    *pComponent_info,
                                XBOOL                     *pIs_available);

STATUS XCGetXconnId(XCONNECTION xconn, XCONNID *conn_id);

void CheckAndActOnExistingXconnState(XCONNECTION existing_xconn);

STATUS RequestToStartDecoding(MODULE *self);
STATUS RequestToStopDecoding(MODULE *self);


STATUS XCGetAudioIndex(XCONNECTION xconn, USHORT *audio_index);

STATUS XCGetDefaultContextPcc(CORE_CONNECTION **pccon);
void XCClearXConnectionTimer(XCONNECTION xconnection);
STATUS XCGetFrontendXconnList(PRODUCER_DEV_TYPE prod_type,DEVICE_NO tuner_no, UBYTE *num_xconn, XCONNECTION *xconn_list);
STATUS  XCCheckTunerIDConnected(DEVICE_NO tuner_id, PRODUCER_DEV_TYPE desc_type);
#ifdef ENABLE_USB_FRONTEND_SUPPORT
STATUS ActionExternalFrontEndUpdate(void *payload);
void XCUpdateConnectivityArray(DEVICE_NO demux_no, ULONG capability);
void UpdateExternalFrontEndInfo(SVM_PL_EXTERNAL_FRONTEND_UPDATE *usb_tuner_info);
STATUS XCResumeXConnection(CORE_CONNECTION *pcc, BOOLEAN tune_frontend);
STATUS XCFrontendConfigBeforeDemuxInit (XC_PRODUCER *pprod, UBYTE xconn_index);
STATUS XCFrontendConfigAfterDemuxInit (XC_PRODUCER *pprod, UBYTE xconn_index);
STATUS XCResumeFrontendConfigAfterDemuxInit (XC_PRODUCER *pprod, UBYTE xconn_index , BOOLEAN tune_frontend);
STATUS XCCheckTunerConnectivityForXconn(XCONNECTION xconnection);
#endif
BOOLEAN StepScan_IsHybridScan(void);
STATUS XCHandleNullConsumerOnDisabledTuner(CORE_CONNECTION *pcc , BOOLEAN handle_only_null);
void XCHandleXconnDestroyed(CORE_CONNECTION *pcc);
XCONNECTION_HANDLE XCGenerateXconnHandle(void);
void XCResetXconnHandle(void);
XCONN_HANDLE_STATUS XCCompareXconnHandle(XCONNECTION xconn, XCONNECTION_HANDLE req_xc_handle);

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
BOOLEAN XCIsIPCPlayback(CORE_CONNECTION *pcc);
#endif /*ENABLE_MEDIA_GATEWAY_CLIENT*/

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(ENABLE_DEMUX_SHARING) && (defined(ENABLE_MEDIA_GATEWAY) || defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN))
XCONNECTION XCGetDemuxSharingConnection(CORE_CONNECTION *pcc);
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

/* BEGIN_IRIS_LIVE */
/* PURPOSE: prototype hook functions called from existing CORE SERVMON modules */
/* These are functions implemented/provided by xcon_iris_live.c which is
 * IRIS/DAI specific extension to servmon xconn.c module */
#ifdef IRIS_LIVE

void XCON_IRIS_HandleCreate(CORE_CONNECTION *pcc);
void XCON_IRIS_HandleConfigure(CORE_CONNECTION *pcc);
void XCON_IRIS_HandleConfigured(CORE_CONNECTION *pcc);
void XCON_IRIS_HandleRun(CORE_CONNECTION *pcc);
void XCON_IRIS_HandleSignalLoss(CORE_CONNECTION *pcc);
void XCON_IRIS_HandleDecoderCAStop(CORE_CONNECTION *pcc,
                                COMPONENT_TYPE component_type,
                                COMPONENT_STATUS component_status);
void XCON_IRIS_HandleCompSelect(CORE_CONNECTION *pcc,
                                COMPONENT_TYPE component_type,
                                USHORT es_pid, UBYTE es_type,
                                UBYTE stream_type);
void XCON_IRIS_HandleStartDecoding(CORE_CONNECTION *pcc,
                                COMPONENT_TYPE component_type);
void XCON_IRIS_HandleStopDecoding(CORE_CONNECTION *pcc,
                                COMPONENT_TYPE component_type,
                                COMPONENT_STATUS component_status);
void XCON_IRIS_HandleVideoRunning(CORE_CONNECTION *pcc,
                                USHORT video_espid,
                                COMPONENT_STATUS video_component_status);
void XCON_IRIS_HandleReceivedPMT(CORE_CONNECTION *pcc, TAG received_pmt_context);
void XCON_IRIS_HandleStop(CORE_CONNECTION *pcc);
void XCON_IRIS_HandleFree(CORE_CONNECTION *pcc);
void XCON_IRIS_HandleDestroyed(CORE_CONNECTION *pcc);

void ActionClockSyncPrimed(void *payload);
void ActionVideoParamsChanged(void *payload);
#endif /* IRIS_LIVE */
/* END_IRIS_LIVE */

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with NULL */
#ifdef IRIS_DATA
void XCON_IRIS_HandleNullConnnected(CORE_CONNECTION *pcc);
void XCON_IRIS_HandleNullStop(CORE_CONNECTION *pcc);
#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

#endif


