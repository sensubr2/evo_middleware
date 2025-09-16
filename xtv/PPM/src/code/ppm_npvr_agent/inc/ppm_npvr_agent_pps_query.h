/*****************************************************************************
 *  Copyright (c) 2015  : CISCO
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM NPVR Agent
 *  File Name           : ppm_npvr_agent_pps_query.h
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPM NPVR Agent query interfaces on TMS update
 *                        notifications declaration.
 ******************************************************************************/
#ifndef _PPM_NPVR_AGENT_PPS_QUERY_H_
#define _PPM_NPVR_AGENT_PPS_QUERY_H_

#define PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE_INVALID    (-1)    /* Invalid value of PPM TMS update query request handle */

/* Unique handle of PPM TMS Update query request */
typedef uint32_t PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE;

/* Identifier to match aysnchronous responses with TMS update query requests */
typedef void* PPM_TMS_UPDATE_QUERY_USER_TAG;

/* Structure of PPM NPVR Agent TMS Update Query Response information */
typedef struct _ppm_npvr_agent_query_resp_
{
    PPM_INT_STATUS                 status;              /* Status of Query response */
    void                           *json_body;          /* JSON body of PPSC JSON response */
    JSON_CATALOG_ITEM_DETAILS      *catalog_item;       /* Details of Catalog item, provided if status is OK */
    PPM_TMS_UPDATE_QUERY_USER_TAG  query_user_tag;      /* Client User tag of Query request */
} PPM_NPVR_AGENT_TMS_UPDATE_QUERY_RESP;

typedef PPM_INT_STATUS (*PPM_TMS_UPDATE_QUERY_LISTENER) (PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE     request_handle,
                                                         PPM_NPVR_AGENT_TMS_UPDATE_QUERY_RESP   *query_response);

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_StartTMSUpdateQueryRequest
*
******************************************************************************/
/*!
*  \brief         This function will start TMS update Query request by creating
*                  session and initiating PPS request with notification handle.
*
*  \param[in]     notification_handle - Notification handle string reference.
*  \param[in]     notification_hdl_len - length of notification string.
*  \param[in]     query_listener - Client Listener for request.
*  \param[in]     query_user_tag - Client user tag for request.
*  \param[out]    request_handle - Reference to PPM TMS update query request handle.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_StartTMSUpdateQueryRequest(uint8_t                              *notification_handle,
                                                        uint16_t                             notification_hdl_len,
                                                        PPM_TMS_UPDATE_QUERY_LISTENER        query_listener,
                                                        PPM_TMS_UPDATE_QUERY_USER_TAG        query_user_tag,
                                                        PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE  *request_handle);

PPM_INT_STATUS PPM_nPVRAgentProcessQueryPPSResponse(PPSC_API_RESPONSE   *pps_response);

PPM_INT_STATUS PPM_nPVRAgentProcessQueryRetryTimerTimeout(PPM_TMS_UPDATE_QUERY_REQUEST_HANDLE   req_handle);

#endif /* _PPM_NPVR_AGENT_PPS_QUERY_H_ */

