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
*  Task/Module Name : CAL
*  File Name        : cal_sienq.h
*  Author           : Rohit Ballurgi
*  Originated       : 26/7/2011
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
#ifndef __CAL_SIENQ__
#define __CAL_SIENQ__

#define MAX_SYNOPSIS_LEN 255
#define MAX_LONG_SYNOPSIS_LEN (1300)
#define CAL_MAX_PRIVATE_DATA_LENGTH (255)
#define CAL_MAX_ADD_INFO_LEN (35)
#define CAL_MAX_UPID_LEN (16)

/* ULive01125589: event name is not fully displayed. */
/* This config value should be equal to EPGE_NV_MAX_EVENT_NAME_SIZE */
#ifdef CORE_CONFIG_MAX_EVENT_TITLE_LENGTH
/*ULive01729047*/
#define MAX_TITLE_LEN     (CORE_CONFIG_MAX_EVENT_TITLE_LENGTH)+1
#else /* !CORE_CONFIG_MAX_EVENT_TITLE_LENGTH */
#define MAX_TITLE_LEN        (33)
#endif /* CORE_CONFIG_MAX_EVENT_TITLE_LENGTH */


/* Default values of project configuration params */
#ifdef CORE_CONFIG_IP_CMDC_SERVICELIST_UPDATE_TIME
#define CAL_SERVICELIST_UPDATE_TIME 	(CORE_CONFIG_IP_CMDC_SERVICELIST_UPDATE_TIME)
#else /* !CORE_CONFIG_IP_CMDC_SERVICELIST_UPDATE_TIME */
#define CAL_SERVICELIST_UPDATE_TIME		(3 * 60 * 60 * 50)
#endif /* CORE_CONFIG_IP_CMDC_SERVICELIST_UPDATE_TIME */

#ifdef CORE_CONFIG_IP_CMDC_EVENTLIST_UPDATE_TIME
#define CAL_EVENTLIST_UPDATE_TIME 	(CORE_CONFIG_IP_CMDC_EVENTLIST_UPDATE_TIME)
#else /* !CORE_CONFIG_IP_CMDC_EVENTLIST_UPDATE_TIME */
#define CAL_EVENTLIST_UPDATE_TIME	(3 * 60 * 60 * 50)
#endif /* CORE_CONFIG_IP_CMDC_EVENTLIST_ UPDATE _TIME */

#ifdef CORE_CONFIG_IP_CMDC_EVENTLIST_UPDATE_RANDOMIZATION_BASE
#define CAL_EVENTLIST_UPDATE_RANDOMIZATION_BASE 	(CORE_CONFIG_IP_CMDC_EVENTLIST_UPDATE_RANDOMIZATION_BASE)
#else /* !CORE_CONFIG_IP_CMDC_EVENTLIST_UPDATE_RANDOMIZATION_BASE */
#define CAL_EVENTLIST_UPDATE_RANDOMIZATION_BASE	(10)
#endif /* CORE_CONFIG_IP_CMDC_EVENTLIST_UPDATE_RANDOMIZATION_BASE */


#define CAL_MAX_GRID_WINDOW_SERVICES (OOB_MAX_GRID_SERVICES)
#define CAL_MAX_GRID_WINDOW_SERVICE_EVENTS (OOB_MAX_GRID_EVENTS)

#ifdef CORE_CMDC_DBG
#define PRINT_RETURN_STATUS(X) CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__,"ret_status 0x%x",X))
#else /* !CORE_CMDC_DBG */
#define PRINT_RETURN_STATUS(X)
#endif /* CORE_CMDC_DBG */

#ifdef CORE_CMDC_DBG
#define PRINT_SERVICE_REF(X) CAL_MSG((CORE_SEVERITY_NONE,            \
                                      INS_FILE_LINE,                 \
                                      __func__,                  \
                                      "serv_ref 0x%x 0x%x 0x%x",     \
                                      (X).service_id,                 \
                                      (X).transport_stream_id,         \
                                      (X).original_network_id))
#else /* !CORE_CMDC_DBG */
#define PRINT_SERVICE_REF(X)
#endif /* CORE_CMDC_DBG */

/*ULive01502235 [HEADEND] [ASTRO_5C_PVR-SAT-5C-098]The Video Mosaic application is not working properly*/
#define GET_SERVICE_REF(serv_ref,dvb_event_ref)    (serv_ref.service_id = dvb_event_ref->service_id, \
                                                    serv_ref.transport_stream_id = dvb_event_ref->transport_stream_id, \
                                                    serv_ref.original_network_id = dvb_event_ref->original_network_id)

#ifdef CORE_CMDC_DBG
#define PRINT_EVENT_REF(X) CAL_MSG((CORE_SEVERITY_NONE,                \
                                      INS_FILE_LINE,                   \
                                      __FUNCTION__,                    \
                                      "event_ref 0x%x 0x%x 0x%x 0x%x", \
                                      X->event_id,                     \
                                      X->service_id,                   \
                                      X->transport_stream_id,           \
                                      X->original_network_id))
#else /* !CORE_CMDC_DBG */
#define PRINT_EVENT_REF(X)
#endif /* CORE_CMDC_DBG */


#define CAL_OOB_CHECK(X) (X & (UBYTE)(GRID_FLAG_OUT_OF_BAND))
#define CAL_OOB_ASYNC_CHECK(X) (X == (UBYTE)(GRID_FLAG_OUT_OF_BAND | GRID_FLAG_ASYNC))
#define CAL_OOB_SYNC_CHECK(X) (X == (UBYTE)(GRID_FLAG_OUT_OF_BAND | GRID_FLAG_SYNC))
#define COPY_SERV_REF(dest_serv_ref,src_serv_ref) memcpy(dest_serv_ref,src_serv_ref,sizeof(SERVICE_REF))


typedef struct cmdc_grid_req
{
	SERVICE_REF service_ref;
	STATUS cal_status;
	BOOLEAN oob;
}CAL_GRID_REQ;

typedef struct cal_grid_window_service_list
{
	CAL_GRID_REQ serv_list[CAL_MAX_GRID_WINDOW_SERVICES];
	ULONG num_of_services;
}CAL_GRID_WINDOW_SERV_LIST;

typedef struct cal_grid_ev
{
    NDS_TIME start_date_time;
    CRID_INFO crid_info;
    ULONG event_duration;
    USHORT event_id;
    USHORT price;
    BOOLEAN is_ippv;
    BOOLEAN is_oppv;
    BOOLEAN synopsis_included;
    USHORT event_title_length;
    UBYTE event_title[MAX_TITLE_LEN];
    UBYTE event_rating;
    UBYTE event_content;
    UBYTE user_nibble;
    USHORT synopsis_len;
    UBYTE synopsis[MAX_SYNOPSIS_LEN];
#ifdef OLD_LONG_SYNOPSIS_IMPL
	UBYTE long_synopsis[MAX_LONG_SYNOPSIS_LEN];
#else /* !OLD_LONG_SYNOPSIS_IMPL */
	MEMORY_TAG long_synopsis;
#endif /* OLD_LONG_SYNOPSIS_IMPL */
    USHORT private_data_len;
    UBYTE private_data_byte[CAL_MAX_PRIVATE_DATA_LENGTH];
    UBYTE additional_info_len;
    UBYTE additional_info[CAL_MAX_ADD_INFO_LEN];
}CAL_GRID_EV;


#ifdef CORE_CONFIG_IP_SERVICE_LIST_TIMEOUT
#define CAL_SERVICE_LIST_TIMEOUT CORE_CONFIG_IP_SERVICE_LIST_TIMEOUT
#else
#define CAL_SERVICE_LIST_TIMEOUT (5*50)
#endif /*CORE_CONFIG_IP_SERVICE_LIST_TIMEOUT*/

#ifdef CORE_CONFIG_SAT_SERVICE_LIST_TIMEOUT
#define CAL_SAT_SERVICE_LIST_TIMEOUT CORE_CONFIG_SAT_SERVICE_LIST_TIMEOUT
#else
#define CAL_SAT_SERVICE_LIST_TIMEOUT (20*50)
#endif /*CORE_CONFIG_IP_SERVICE_LIST_TIMEOUT*/

extern OS_EVENT* g_cal_service_list_sem ;
extern OS_EVENT* g_cal_event_list_sem;

/*CQ 1728230*/
/*
  Passing the err value as X in the Pend Functions for Service List and Event List
  The Address of X is passed in OSSemPend Function
  and the Print for error condition after calling OSSemPend is done here in order to
  unnessesarily putting else case in the caller of this macro
  */

#define SERVICE_LIST_SEM_PEND(X)   { CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__ , "Pend | Service List Semaphore"));\
                                                       OSSemPend(g_cal_service_list_sem, OS_NO_TIMEOUT, &X);\
                                                       if (X != OS_NO_ERR) {CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,__func__,"SEM PEND FAILED"));}}

#define SERVICE_LIST_SEM_POST() {(void)OSSemPost(g_cal_service_list_sem);\
                                                 CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__ , "Post | Service List Semaphore"));}


#define EVENT_LIST_SEM_PEND(X)   { CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__, "Pend | Event List Semaphore"));\
                                                    OSSemPend(g_cal_event_list_sem, OS_NO_TIMEOUT, &X);\
                                                     if (X != OS_NO_ERR) {CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,__func__,"SEM PEND FAILED"));}}


#define EVENT_LIST_SEM_POST()  {(void)OSSemPost(g_cal_event_list_sem);\
                                               CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__, "Post | Event List Semaphore"));}
typedef struct cmdc_si_get_group_member_req
{
	UBYTE num_members;
}CMDC_SI_GET_GROUP_MEMBER_REQ;

typedef enum core_notification_type
{
    CAL_INVALID_NOTIFICATION,
    CAL_BOUQUET_ID_REGISTERED,
    CAL_IP_ADDRESS_ACQUIRED,
    CAL_CMDC_SERVER_ADDRESS_SET,
    CAL_SAC_STATUS_UPDATED,
    CAL_TDT_AVAILABLE,
    CAL_EITSC_FINISH_SCHEDULE_ORDER,
    CAL_SERVICE_LIST_ACQUIRED,
    CAL_SNTPC_INITIALIZED,
    CAL_REGION_CODE_INITIALIZED,
    CAL_SNTPC_STOPPED,
    CAL_LANGUAGE_CHANGE,
    CAL_NOTIFICATION_TYPE_LAST
}CAL_NOTIFICATION_TYPE;

typedef enum cal_service_delivery_type
{
    CAL_SERVICE_DEL_INVALID,
    CAL_SERVICE_DEL_ABR,
    CAL_SERVICE_DEL_CABLE,
    CAL_SERVICE_DEL_SATELLITE,
    CAL_SERVICE_DEL_MULTICAST
}CAL_SERVICE_DELIVERY_TYPE;

typedef struct
{
    CAL_NOTIFICATION_TYPE notification_type;
    union
    {
	USHORT cal_bouquet_id;
    }data;
}PL_CAL_NOTIFICATION;

/****************************************************************************
 *
 *  Function Name : Cal_GetEpgInformation
 *  Description   : To get the sdt epg information from out of band.
 *
 *  Arguments     : [IN]  SERVICE_REF *service_ref : the service for which the
 *                        EPG information is to be extracted
 *                  [OUT] EPG_INFO_FROM_SDT *epg_information : num of genres and
 *                        genre details
 *
 *  Modifies      : epg_information : fills in the structure
 *
 *  Returns       : OK if the EPG_INFO_DESCRIPTOR is found
 *                  ILLEGAL_PARAMETER if an invalid input is supplied
 *                  NOT_OK if failure
 *
 ******************************************************************************/
STATUS Cal_GetEpgInformation (const SERVICE_REF *service_ref, EPG_INFO_FROM_SDT *epg_information);

/******************************************************************************
 *
 *  Function Name : Cal_GetServiceName
 *  Description   : Gets the service name
 *
 *  Params        : [IN]  const SERVICE_REF *service_ref
 *                  [IN]  UBYTE max_size
 *                  [OUT] UBYTE *name
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_GetServiceName(const SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size);

/******************************************************************************
 *
 *  Function Name : Cal_GetServiceName
 *  Description   : Gets the service provider
 *
 *  Params        : [IN]  const SERVICE_REF *service_ref
 *                  [IN]  UBYTE max_size
 *                  [OUT] UBYTE *provider
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_GetServiceProvider(const SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size);

/*******************************************************************************
 *
 *  Function Name : Cal_GetServiceInfo
 *  Description   : Extracts the service info for the requested service from out
 *                  of band
 *
 *  Parameters    : [IN]  const SERVICE_REF *service_ref
 *                  [OUT] SERV_INFO *service_info
 *
 *  Changes       : SERV_INFO *service_info
 *
 *  Returns       : status    OK
 *                            NOT_OK
 *                            ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS Cal_GetServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info);

/* ULive01939462 */
/*******************************************************************************
 *
 *  Function Name : Cal_CheckServiceDeliveryTypeForABR
 *  Description   : Checks if the service delivery type is ABR or NOT
 *
 *  Parameters    : [IN]  const SERVICE_REF *service_ref
 *
 *  Changes       : SERV_INFO *service_info
 *
 *  Returns       :  OK - if the service ype is ABR
 *                            NOT_OK - otherwise
 *
 ******************************************************************************/
STATUS Cal_CheckServiceDeliveryTypeForABR(SERVICE_REF *service_ref);

/******************************************************************************
 *
 *  Function Name : Cal_GetNumServices
 *  Description   : Returns number of services in the IP bouquet for which service
 *                  list is acquired from CMDC
 *
 *  Params        : [IN] UBYTE service_type
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
USHORT Cal_GetNumServices(UBYTE service_type);

/*******************************************************************************
 *
 *  Function Name : Cal_GetServiceRef
 *  Description   : To get the number of services from out of band
 *
 *  Parameters    : [IN]  UBYTE *service_type
 *                  [IN]  USHORT *service_number
 *                  [OUT] SERVICE_REF *service_ref
 *
 *  Returns       : status    OK
 *                            NOT_OK
 *                            ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS Cal_GetServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref);

/*******************************************************************************
 *
 *  Function Name : Cal_GetServiceType
 *  Description   : To get the service type of a service of bouquet
 *
 *  Parameters    : [IN]  USHORT *bouquet_id
 *                  [IN]  SERVICE_REF *service_ref
 *                  [OUT] UBYTE *service_type
 *
 *  Returns       : status    OK
 *                            NOT_OK
 *
 ******************************************************************************/
STATUS Cal_GetServiceType(const SERVICE_REF *service_ref, UBYTE *service_type);

/******************************************************************************
 *
 *  Function Name : Cal_GetPseudoChannel
 *  Description   : Function takes 'this_ch' number as input, it returns first
 *                  pseudo channel number, last pseudo channel number and previous
 *                  and next pseudo channel number to the 'this_ch'
 *
 *  Params        : [IN/OUT] PSEUDO_STORAGE *pseudo_store
 *  Changes       :	none
 *  Returns       : STATUS OK     success
 *                         ERROR  failure
 *
 ******************************************************************************/
STATUS Cal_GetPseudoChannel(PSEUDO_STORAGE *pseudo_store);

/******************************************************************************
 *
 *  Function Name : Cal_GetNextPseudoChNum
 *  Description   : Returns next pseudo channel number to the requested
 *                  channel number
 *
 *  Params        : [IN]  USHORT this_ch
 *                  [OUT] USHORT *next_ch
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_GetNextPseudoChNum(USHORT this_ch, USHORT *next_ch);

/******************************************************************************
 *
 *  Function Name : Cal_GetPrevPseudoChNum
 *  Description   : Returns previous pseudo channel number to the requested
 *                  channel number
 *
 *  Params        : [IN]  USHORT this_ch
 *                  [OUT] USHORT *prev_ch
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_GetPrevPseudoChNum(USHORT this_ch, USHORT *prev_ch);

/*******************************************************************************
 *
 *  Function Name : Cal_ServiceRefToPseudoCh
 *  Description   : This function will convert a service reference into a
 *                : pseudo channel number
 *
 *  Parameters    : [IN]  const SERVICE_REF *service_ref : service reference
 *                : [OUT] USHORT *ch_no : pseudo channel number
 *
 *  Modifies      : ch_no
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS Cal_ServiceRefToPseudoCh(const SERVICE_REF *service_ref, USHORT *ch_no);

/******************************************************************************
 *
 *  Function Name : Cal_PseudoChToServiceRef
 *  Description   : Maps pseudo channel number to its corresponding service reference
 *
 *  Params        : [IN]  USHORT ch_no
 *                  [OUT] SERVICE_REF *service_ref
 *  Changes       : none
 *  Returns       : STATUS OK      success
 *                         NOT_OK  failure
 *
 ******************************************************************************/
STATUS Cal_PseudoChToServiceRef(USHORT ch_no, SERVICE_REF *service_ref);

/*******************************************************************************
 *
 *  Function Name : GetBouquetIdBySourceType
 *  Description   : Gets the bouquet_id for the input source type if available
 *
 *  Parameters    : [IN]  FRONTEND_TYPE source
 *                  [OUT] USHORT *bouquet_id
 *  Changes       :
 *  Returns       : status OK: success
 *                         Error: Unsuccess
 *
 ******************************************************************************/
STATUS GetBouquetIdBySourceType(FRONTEND_TYPE source, USHORT *bouquet_id);



/******************************************************************************
 *
 *  Function Name : Cal_HandleNewIpAddress
 *  Description   : Will be called, when box gets ip address first time,
 *                  if bouquet id is already registered, servicelist will be
 *                  requested
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_HandleNewIpAddress(void);

/******************************************************************************
 *
 *  Function Name : Cal_HandleNewBoquetID
 *  Description   : Will be called, when application registers bouquet id,
 *                  if box has got ip address, servicelist will be
 *                  requested immediately.
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_HandleNewBoquetID(void);


/******************************************************************************
 *
 *  Function Name : Cal_HandleNewBoquetIDForConfigDoc
 *  Description   : Will be called, when application registers bouquet id,
 *                  if box has got ip address, CMDC query will be sent immediately
 *		    to get the config doc response.
 *
 *  Params        : bouquet_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_HandleNewBoquetIDForConfigDoc(USHORT bouquet_id);

/******************************************************************************
 *
 *  Function Name : Cal_GetBouquetID
 *  Description   : Will be called, to get the bouquet id to be filled in the
 *		    CMDC query for config doc.
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : bouquet_id
 *
 ******************************************************************************/
USHORT Cal_GetBouquetID(void);

/******************************************************************************
 *
 *  Function Name : Cal_CommenceScheduleOrder
 *  Description   : To notify application has started registering ip services
 *					for eitsc
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
STATUS Cal_CommenceScheduleOrder(void);

/******************************************************************************
 *
 *  Function Name : Cal_FinishScheduleOrder
 *  Description   : This is a callback function, called once application
 *					stops registering eit services,
 *                  if service list is acquired and tdt is arrived,
 *                  then start scheduling eitsc for ip services with cmdc
 *
 *  Params        : none
 *
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
void Cal_FinishScheduleOrder(void);

/******************************************************************************
 *
 *  Function Name : Cal_EnableEitService
 *  Description   : Used to register eit services with cal
 *
 *  Params        : const SERVICE_REF *service_ref
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS Cal_EnableEitService(const SERVICE_REF *service_ref);

/*******************************************************************************
 *
 *  Function Name : GetBouquetInfo
 *  Description   : Returns bouquet information for the requested bouquet id
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
BOUQUET_INFO* GetBouquetInfo(USHORT bouquet_id);

/******************************************************************************
 *
 *  Function Name : Cal_SetServiceListUpdateTimer
 *  Description   : Sets timer for servicelist refresh
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SetServiceListUpdateTimer(ULONG time_delay_ticks);

/******************************************************************************
 *
 *  Function Name : Cal_SetEventListUpdateTimer
 *  Description   : Sets timer for event list update
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SetEventListUpdateTimer(void);

/******************************************************************************
 *
 *  Function Name : Cal_SetEventListUpdateTimer_Ex
 *  Description   : Sets timer for event list update
 *
 *  Params        : _in_ ULONG delay
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SetEventListUpdateTimer_Ex(ULONG delay);

/******************************************************************************
 *
 *  Function Name : Cal_SIGridInfoRequest
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS Cal_SIGridInfoRequest(GENRE_SCH_GRID_EVENT *p_grid_event,
                             UBYTE max_size,
                             UBYTE *num_events_in_response,
                             const SERVICE_REF *service_reference,
                             UBYTE present_following);

/******************************************************************************
 *
 *  Function Name : Cal_GetExtendedEventInfo
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS Cal_GetExtendedEventInfo(EXTENDED_EVENT_INFO *p_event_info,
                                const SERVICE_REF *service_ref,
                                USHORT event_id);

/******************************************************************************
 *
 *  Function Name : Cal_GetEventInfoFromGridResp
 *  Description   : Used to get the event information from grid response,
 *                  intermediate buffer
 *
 *  Params        :[IN]  const SERVICE_REF *service_ref,
 *                 [IN]  USHORT event_id,
 *                 [IN]  MEMORY_TAG resp_tag,
 *                 [OUT] CAL_GRID_EV *event_info
 *  Changes       : none
 *  Returns       : STATUS OK success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_GetEventInfoFromGridResp(const SERVICE_REF *service_ref,
	                                USHORT event_id,
	                                MEMORY_TAG resp_tag,
	                                CAL_GRID_EV *event_info);

/******************************************************************************
 *
 *  Function Name : Cal_GetEventInfoByEventId
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS Cal_GetEventInfoByEventId(const DVB_EVENT_REF *dvb_event_ref,
                                 GENRE_SCH_GRID_EVENT *event_info,
                                 UBYTE max_size);

/******************************************************************************
 *
 *  Function Name : CALGetCridInfoOOB
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS Cal_GetCridInfoOOB(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info);

/******************************************************************************
 *
 *  Function Name : CALGetExtendedEventInfoOOB
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS Cal_GetExtendedEventInfoOOB(DVB_EVENT_REF *event_ref, EXTENDED_EVENT_INFO *event_extended_info);

/******************************************************************************
 *
 *  Function Name : CALGetSchGridEventInfoOOB
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
    STATUS Cal_GetSchGridEventInfoOOB(DVB_EVENT_REF *event_ref,GENRE_SCH_GRID_EVENT *sch_grid_event);

/******************************************************************************
 *
 *  Function Name : CopyExtendedEventInfoFromGridResps
 *
 *  Description   : Copy Extended event info from grid response
 *
 *  Params        : [IN/OUT] EXTENDED_EVENT_INFO *event_info
 *                : [IN]     const CAL_GRID_EV *grid_ev
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS CopyExtendedEventInfoFromGridResp(EXTENDED_EVENT_INFO *event_info,
											 USHORT event_id,
											 const SERVICE_REF *service_ref);

/******************************************************************************
 *
 *  Function Name : CopyGenreSchGridEventFromGridResp
 *
 *  Description   : Copy grid event from grid response
 *
 *  Params        : [IN]  const CAL_GRID_EV *grid_ev
 *                  [OUT] GENRE_SCH_GRID_EVENT *event_info
 *                : [IN]  UBYTE max_size
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS CopyGenreSchGridEventFromGridResp(GENRE_SCH_GRID_EVENT *event_info,
											 USHORT event_id,
                                             SERVICE_REF *service_ref,
                                             UBYTE max_size);

/******************************************************************************
 *
 *  Function Name : Cal_SIGridWindowRequest
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS Cal_ProcessGridWindowInBandEvents(TIME_STAMP request_start_time,
                                         TIME_STAMP request_end_time,
                                         const SERVICE_REF *service_ref,
                                         GRID_EVENT_INFO *grid_resp_ev,
                                         const GRID_WINDOW_RESP *grid_resp,
                                         UBYTE *total_events_retrieved,
                                         USHORT info_req_flag);

/******************************************************************************
 *
 *  Function Name : CheckIfOobGridQueryRequired
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS CheckIfOobGridQueryRequired(TIME_STAMP request_start_time,
                                                        TIME_STAMP request_end_time,
                                                        const SERVICE_REF *service_ref,
                                                        UBYTE max_num_events);

/******************************************************************************
 *
 *  Function Name : SendCmdcSiGridWindowRequest
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS SendCmdcSiGridWindowRequest(UBYTE synch_flag,
									   const GRID_WINDOW_REQ *grid_req,
									   GRID_WINDOW_RESP *app_buff,
									   const USHORT *si_req_id,
									   const CAL_GRID_WINDOW_SERV_LIST *req_serv_list);


/******************************************************************************
 *
 *  Function Name : CopyCmdcGridResp
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS CopyCmdcGridResp(GRID_WINDOW_RESP *app_buff,
							const NDS_TIME *start_date_time,
							ULONG window_duration,
							USHORT grid_flag);

/******************************************************************************
 *
 *  Function Name : GenerateRamdomTime
 *  Description   : Function generates a random number,
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : UBYTE random_number
 *
 ******************************************************************************/
UBYTE GenerateRandomTime(void);

/******************************************************************************
 *
 *  Function Name : GenerateRandomTimeFromBase
 *  Description   : Function generates a random number.
 *
 *  Params        : [IN] ULONG base
 *  Changes       : none
 *  Returns       : ULONG random_number
 *
 ******************************************************************************/
ULONG GenerateRandomTimeFromBase(ULONG base);

/******************************************************************************
 *
 *  Function Name : UpdateCmdcSiEventlist
 *  Description   : Start updating cached event list
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
void UpdateCmdcSiEventlist(void);

/******************************************************************************
 *
 *  Function Name : FreeGridWindowRespMemory
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void FreeGridWindowRespMemory(void* grid_window_resp_tag);

/*******************************************************************************
*
*  Function Name :  ServiceListAcquisitionComplete
*  Description   :
*
*  Parameters    :  void
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
void ServiceListAcquisitionComplete(void);

/******************************************************************************
 *
 *  Function Name : UpdateCmdcSiServicelist
 *  Description   : Refresh service list acquired
 *
 *  Params        : void
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void UpdateCmdcSiServicelist(void);

/******************************************************************************
 *
 *  Function Name : SetServiceListTimerId
 *  Description   : Sets service list timer id
 *
 *  Params        : [IN] ULONG timer_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetServiceListTimerId(ULONG timer_id);

/* ULive01721935 */
/******************************************************************************
 *
 *  Function Name : GetServiceListTimerId
 *  Description   : Gets service list timer id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : f_service_list_timer_id
 *
 ******************************************************************************/
ULONG GetServiceListTimerId(void);

/******************************************************************************
 *
 *  Function Name : ResetServiceListTimerId
 *  Description   : Resets service list timer id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ResetServiceListTimerId(void);

/******************************************************************************
 *
 *  Function Name : SetSATServiceListTimerId
 *  Description   : Sets service list timer id
 *
 *  Params        : [IN] ULONG timer_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetSATServiceListTimerId(ULONG timer_id);

/* ULive01721935 */
/******************************************************************************
 *
 *  Function Name : GetSATServiceListTimerId
 *  Description   : Gets service list timer id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : f_sat_service_list_timer_id
 *
 ******************************************************************************/
ULONG GetSATServiceListTimerId(void);

/******************************************************************************
 *
 *  Function Name : ResetSATServiceListTimerId
 *  Description   : Resets service list timer id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ResetSATServiceListTimerId(void);

/******************************************************************************
 *
 *  Function Name : HandleServiceListTimeOut
 *  Description   : Called when service list acquisition times out
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void HandleServiceListTimeOut(void);


/******************************************************************************
 *
 *  Function Name : HandleSATServiceListTimeOut
 *  Description   : Called when service list acquisition times out
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void HandleSATServiceListTimeOut(void);


/******************************************************************************
 *
 *  Function Name : Cal_GetInbandEventDescription
 *  Description   : Gets the event synopsis for the requested ip service event
 *                  if the event is available in cache
 *
 *  Input Params  : [IN]     const DVB_EVENT_REF *dvb_event_ref
 *                  [OUT]    UBYTE *event_description
 *                  [IN/OUT] USHORT *max_size
 *
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_GetInbandEventDescription(const DVB_EVENT_REF *dvb_event_ref,
                                     UBYTE *event_description,
                                     USHORT *max_size);


/******************************************************************************
 *
 *  Function Name : SetCmdcSiTimer
 *  Description   : Sets timer
 *
 *  Params        : [IN] ULONG delay    time delay to be set
 *                  [IN] ULONG msg_ev    event to be posted on timeout
 *  Changes       : none
 *  Returns       : timer id
 *
 ******************************************************************************/
ULONG SetCmdcSiTimer(ULONG delay, ULONG msg_ev);
STATUS Cal_DisableEitService(const SERVICE_REF *service_ref);
STATUS Cal_DisableAllEitServices(void);

/****************************************************************************
*
*  Function Name : Cal_ClearEventListTimer
*  Description   : Clear Event List Timer
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_ClearEventListTimer(void);


/******************************************************************************
 *
 *  Function Name : DvbEventRefToServiceRef
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void DvbEventRefToServiceRef(SERVICE_REF *service_ref,
                             const DVB_EVENT_REF *event_ref);

STATUS Cal_GetDVBExtendedEventInfo(const DVB_EVENT_REF *dvb_event_ref,
                                          UBYTE *event_description, USHORT *max_size);

STATUS Cal_GetLongSynopsisFromGridResp(const DVB_EVENT_REF *dvb_event_ref,
                                       UBYTE *event_description,
                                       USHORT *max_size);

ULONG Eitsc_GetNumServices(void);
#ifndef ENABLE_EMD_SUPPORT
SERVICE_REF *Eitsc_GetServiceRef(USHORT service_index);
#else
STATUS Eitsc_GetServiceRef(USHORT service_index, SERVICE_REF *serv_ref);
#endif
STATUS PostDisableBouquetToCalTask(void);
STATUS CALCridInfoInband(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info);
void Cal_HandleNewCMDCServer(void);
STATUS CALGetCridInfoGridResponse(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info);
/******************************************************************************
 *
 *  Function Name : CopyServiceRefFromSourceToDest
 *  Description   : Copy service reference from source to destination
 *
 *  Params        : [IN]  const SERVICE_REF *source_serv_ref   source
 *                  [IN]  ULONG num_of_services                number of services
 *                  [OUT] SERVICE_REF *dest_serv_ref           destination
 *  Returns       : none
 *
 ******************************************************************************/
void CopyServiceRefFromSourceToDest(SERVICE_REF *dest_serv_ref,
                                    const SERVICE_REF *source_serv_ref,
                                    ULONG num_of_services);

/******************************************************************************
 *
 *  Function Name : SetServiceListTimer
 *  Description   : Sets service list timer clearing existing if present
 *
 *  Params        : [IN] ULONG delay : delay after which timeout should happen
 *                  [IN] ULONG msg_ev : event to be posted upon timeout
 *  Returns       : none
 *
 ******************************************************************************/
void SetServiceListTimer(ULONG delay, ULONG msg_ev);

void PostDefaultInterfaceEventToCal(void);
/****************************************************************************
*
*  Function Name : Cal_SetServiceListTimer
*  Description   : Request cal task to set service list timer
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_SetServiceListTimer(void);

STATUS GetEventInfoByEventIdCALInband(DVB_EVENT_REF *dvb_event_ref,
												GRID_EVENT_INFO *p_event_info);

STATUS GetEventInfoByEventIdCALOOB(DVB_EVENT_REF *dvb_event_ref, GRID_EVENT_INFO *p_event_info);


/*******************************************************************************
*
*  Function Name :  NotifyRecordPermitted
*  Description   :  Notify the application that recording and booking is
*                   permitted
*
*  Parameters    :  void
*  Changes       :  None.
*  Returns       :  None.
*
******************************************************************************/
/*ULive01124563:-CLONE of 1118799: [PTM] Reminder alert is not displayed
and STB does not tunes to the service on which event was booked ...*/
void NotifyRecordPermitted(void);

STATUS Cal_GetEventInfoByTime(const DVB_EVENT_REF *dvb_event_ref,
                                 GENRE_SCH_GRID_EVENT *event_info,
                                 TIME_STAMP event_start_time,
                                 BOOLEAN *oob_data);

ULONG CAL_GetEITDBAllEventsAscending(SERVICE_REF *serv_ref,ULONG start_index,ULONG req_num_results,
                                     USHORT *event_id_list,ULONG *total_num_results);

ULONG CAL_GetEITDBAllEventsDescending(SERVICE_REF *serv_ref,ULONG start_index,ULONG req_num_results,
                                      USHORT *event_id_list,ULONG *total_num_results);

STATUS CAL_GetEventIdByOffset(SERVICE_REF *serv_ref,USHORT event_offset_idx,USHORT *event_id);

STATUS CAL_GetEITDBInBandEvent(SERVICE_REF *service_reference,UBYTE present_following,
                                 NDS_TIME *request_start_time,BOOLEAN first_event,
                                 ULONG *event_duration,USHORT *event_id,USHORT *event_offset_index);

STATUS Cal_GetServiceDeliveryType(const SERVICE_REF *service_ref,CAL_SERVICE_DELIVERY_TYPE *del_type);

#endif /* #ifndef __CAL_SIENQ__ */
