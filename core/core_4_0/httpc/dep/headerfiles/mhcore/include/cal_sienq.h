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

#define MAX_TITLE_LEN    35
#define MAX_SYNOPSIS_LEN 255
#define CAL_MAX_PRIVATE_DATA_LENGTH (255)
#define CAL_MAX_ADD_INFO_LEN (35)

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

typedef struct cmdc_grid_req
{
	SERVICE_REF service_ref;
	STATUS cal_status;
}CAL_GRID_REQ;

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
    USHORT private_data_len;
    UBYTE private_data_byte[CAL_MAX_PRIVATE_DATA_LENGTH];
    UBYTE additional_info_len;
    UBYTE additional_info[CAL_MAX_ADD_INFO_LEN];
}CAL_GRID_EV;

typedef void (*SERVICE_LIST_TIMEDOUT)(void);

#ifdef CORE_CONFIG_IP_SERVICE_LIST_TIMEOUT
#define CAL_SERVICE_LIST_TIMEOUT CORE_CONFIG_IP_SERVICE_LIST_TIMEOUT
#else
#define CAL_SERVICE_LIST_TIMEOUT (5*50)
#endif /*CORE_CONFIG_IP_SERVICE_LIST_TIMEOUT*/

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
STATUS Cal_FinishScheduleOrder(void);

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
                             UBYTE present_following,
                             BOOLEAN oob);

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
void CopyExtendedEventInfoFromGridResp(EXTENDED_EVENT_INFO *event_info,
                                       const CAL_GRID_EV *grid_ev);

/******************************************************************************
 *
 *  Function Name : CopyGenreSchGridEventFromGridResp
 *
 *  Description   : Copy grid event from grid response
 *
 *  Params        : [IN]  const CAL_GRID_EV *grid_ev
 *                : [IN]  USHORT event_id
 *                  [OUT] GENRE_SCH_GRID_EVENT *event_info
 *                  [IN]  UBYTE max_size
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
                                   UBYTE max_num_of_events,
                                   const SERVICE_REF *service_ref);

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
STATUS SendCmdcSiGridWindowRequest(const UBYTE synch_flag,
                                   const GRID_WINDOW_REQ *grid_req,
                                   GRID_WINDOW_RESP *grid_resp,
                                   MEMORY_TAG *grid_window_resp_tag,
                                   const USHORT *si_req_id,
                                   const CAL_GRID_REQ *cal_grid_req,
                                   UBYTE num_cal_services);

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
STATUS CopyCmdcGridResp(GRID_WINDOW_RESP *grid_resp,
                               MEMORY_TAG resp_tag,
                               USHORT info_req_flag,
                               NDS_TIME start_date_time,
                               ULONG window_duration);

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
UBYTE GenerateRamdomTime(void);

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

/******************************************************************************
 *
 *  Function Name : CAL_SetCmdcServerLocaiton
 *  Description   : Set cmdc server location with cmdc client
 *
 *  Params        :[IN] DELIVERY_DESC *delivery_desc    delivery parameters
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS CAL_SetCmdcServerLocaiton(const DELIVERY_DESC *delivery_desc);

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
 *  Function Name : setServiceListAcqTimeoutCB
 *  Description   : Sets service list acquisition callback
 *
 *  Params        : [IN] SERVICE_LIST_TIMEDOUT callback
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void setServiceListAcqTimeoutCB(SERVICE_LIST_TIMEDOUT callback);

/******************************************************************************
 *
 *  Function Name : resetServiceListAcqTimeoutCB
 *  Description   : Resets service list acquisition callback
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void  resetServiceListAcqTimeoutCB(void);

/******************************************************************************
 *
 *  Function Name : SetServiceListTimerId
 *  Description   : Sets service list timer id
 *
 *  Params        : [IN] UBYTE timer_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetServiceListTimerId(UBYTE timer_id);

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
 *  Function Name : SetCmdcSiTimer
 *  Description   : Sets timer 
 *
 *  Params        : [IN] ULONG delay    time delay to be set
 *                  [IN] ULONG msg_ev    event to be posted on timeout
 *  Changes       : none
 *  Returns       : timer id
 *
 ******************************************************************************/
UBYTE SetCmdcSiTimer(ULONG delay, ULONG msg_ev);

#endif /* #ifndef __CAL_SIENQ__ */
