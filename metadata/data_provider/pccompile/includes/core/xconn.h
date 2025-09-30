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

#define XC_MAX_NUM_DEMUXES        8

#define MAX_OPEN_XCONNECTIONS    XC_MAX_NUM_DEMUXES
#define XC_MAX_NUM_DEMUX_GROUPS     XC_MAX_NUM_DEMUXES /* It may be changed as configurable along with nsr changes */

/* Max number of opened files to record */
#define XC_MAX_NUM_RECORD_FILES     4

#define XC_MAX_NUM_RECORD_XCONN   4


#define XC_MAX_NUM_PLAY_FILES       4    /* Changed from 1 to 4 to support multiple playback */

#define MAX_PENDING_XCONNECTIONS    8
#define MAX_XCONNECTIONS            (MAX_OPEN_XCONNECTIONS + MAX_PENDING_XCONNECTIONS)
#define MAX_XCONNECTION_NUMBER      (0xFFFFFF00) /* the last 256 bytes are reserved for specific uses or 
                                                    use by other components. Eg: SHIM, media streamer etc.*/

/* ULive01170731 */
#ifndef XTVSER_SUPPORT_OLD_IP_NAMES
#define XLOCATOR_TYPE_IP (XLOCATOR_TYPE_IP_PROGRAM)
#else /* XTVSER_SUPPORT_OLD_IP_NAMES */
#define XLOCATOR_TYPE_IP (XLOCATOR_TYPE_IP_VOD)
#endif /* !XTVSER_SUPPORT_OLD_IP_NAMES */


/***************************************************************
    CONTEXT TO ACCESS PMT (RECORDED OR FROM REAL TS)
***************************************************************/

typedef struct xc_pmt_table_access
{
    STATUS (*Lock)(XCONNECTION xconnection, UBYTE **pmt, DB_ACCESS_CONTROL * pmt_access_ctrol, USHORT service_id);
    void (*Unlock)(XCONNECTION xconnection, DB_ACCESS_CONTROL * pmt_access_ctrol);
} XC_PMT_TABLE_ACCESS;

typedef enum {
    CLIENT_PSC,                 /* PSC is the client */
    CLIENT_VOD_PLAYER,          /* IP is the clinet */
    CLIENT_SERVICE_GROUP_DISCOVERY,   /* Service Group Discovery */
    CLIENT_MHC,
    CLIENT_HTTP_PLAYER              /* HTTP Player is the client */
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
}CLIENT_HANDLER_LIST;

typedef struct Notification_handlers {
    HNDLER_CLIENT_ID    tag;                /* Indicates the Clinet ID  */
    CLIENT_HANDLER_LIST xconn_notify_handler;
    /* function pointers assigned by relevant consumer initialisation */
} NOTIFICATION_HANDLER_LIST;

#ifdef ENABLE_MHC_SUPPORT
#define MHC_CLIENT                   1
#define NUM_DEFAULT_CLIENTS          (1 + MHC_CLIENT)
#define XC_MAX_NOTIFICATION_HANDLERS 2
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
STATUS XCGetXconnOfServiceByType (XCONNECTION *xconnection,  SERVICE_REF* serv_ref, XCONNTYPE xconn_type);
STATUS GetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE* pmt_version);
STATUS SetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE pmt_version);
STATUS SetRecXconnection(XCONNECTION xconnection);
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
#endif /* XCONN_H */



