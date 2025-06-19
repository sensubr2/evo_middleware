/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems                                                        *
*                                                                                                                                          *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                                                             *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.                                            *
* without whose prior written permission its contents must not be published,                                      *
* adapted or reproduced in any form or disclosed or issued to any third party.                                     *
*******************************************************************************
*                                                                                                                                          *
*  Project Name            :  AppEngine                                                                                         *
*  Task/Module Name    :                                                                                                          *
*  File Name                 :  billonview.h                                                                                         *
*  Author                     :  Enen Lobo                                                                                          *
*  Originated                :                                                                                                          *
*                                                                                                                                           *
*  Description               :  Interface to deal with bill on view for HEP content.                                     *
*                                                                                                                                           *
*                                                                                                                                           *
*******************************************************************************
*                                                                                                                                           *
*  Last Modification  (Ref. PVCS for Modification History)                                                                 *
*  -------------------------------------------------------                                                 *
*                                                                                                                                           *
*******************************************************************************/

#ifndef _BILLONVIEW_H_
#define _BILLONVIEW_H_

#define MAX_SUPPORTED_REQ_CACHE_SIZE 5
#define MAX_CATALOG_READ_RETRIES 2
#define TAG_HEP_ASSET_TITLE "assetTitle"

/* View Report Event callback */
typedef void (*ViewReportEventHandler)(USHORT view_report_status, 
    USHORT reason_code);

/* This enum defines the various stages at which view report can be sent. */
typedef enum _REPORTING_STATE
{
    NO_REPORT = 0,
    REPORT_ON_TRIGGER,  
    REPORT_ON_PLAY_START,   /* For adult content, send the view report at the start of playback. */
    REPORT_AFTER_PLAY_STOP, /* For assets with duration less than the trigger offset, 
                                                 send the view report after playback stops. */
    REPORT_AFTER_AV_BLOCK   /* For assets with playback position greater than
                                                 the trigger offset, first block AV & then send the view report. */
} REPORTING_STATE;

/* This structure should be mapped to the constants 
    exposed in ViewReportStatusListener.java */
typedef enum _VIEW_REPORT_STATUS
{
    VIEW_REPORT_STATUS_SUCCESS = 0,
    VIEW_REPORT_STATUS_FAILURE,
    VIEW_REPORT_RETRY_IN_PROGRESS,
    VIEW_REPORT_VALIDATING_PURCHASE
} VIEW_REPORT_STATUS;

/* This structure should be mapped to the constants 
    exposed in ViewReportStatusListener.java */
typedef enum _VIEW_REPORT_REASON_CODE
{
    /* Reason code 0x00, 0x01 defined in VIEW_REPORT_REASON_CODES 
          (apicagen.h) */
    REASON_CODE_VIEW_REPORT_SEND_ERROR = 0x02,
    REASON_CODE_VIEW_REPORT_DATA_FETCH_ERROR = 0x03,
    REASON_CODE_VIEW_REPORT_NOT_REPORTED = 0x04,
    /* Errors 0x10 onwards defined in VIEW_REPORT_REASON_CODES
        (apicagen.h) */
} VIEW_REPORT_REASON_CODE;

typedef enum _BILL_ON_VIEW_EVENT
{
    BILL_ON_VIEW_EVENT_CHANNEL_CHANGE,
    BILL_ON_VIEW_EVENT_VIEW_REPORTED,
    BILL_ON_VIEW_EVENT_LAST
} BILL_ON_VIEW_EVENT;

typedef struct _EVENT_DETAILS
{
    XTV_EVENT_REPORTED_VIEWED_INFO view_report;
    ULONG duration;
    ULONG position;
    UBYTE parental_rating;
    BOOLEAN is_hep;
} EVENT_DETAILS;

typedef struct _VIEW_REPORT_REQUEST_CACHE
{
    XTV_EVENT_REPORTED_VIEWED_INFO  view_report;
    LOCATOR                         xtv_locator;
    BOOLEAN                         is_used;
    BOOLEAN                         retry_in_progress;
    ULONG                           request_tag;
} VIEW_REPORT_REQUEST_CACHE;

typedef struct _VIEW_REPORT_START_PLAY_DATA
{
    NW_EVENT_CACHE nw_event_cache;
    LOCATOR xtv_locator;
    CONTEXT_ID context_id;
    ULONG position;
} VIEW_REPORT_START_PLAY_DATA;

/*****************************************************************************
*
* Function Name :  BILLONVIEW_Init
* Description      :  Init funtion for bill on view module. This function will
*                          identify the number of context available and link the 
*                          view report static buffer to each context.
* Parameters      :  None
* Returns           :  None.
*
*****************************************************************************/
void BILLONVIEW_Init(void);

/*****************************************************************************
*
* Function Name :   ENGAPIBillOnViewRegisterViewReportCallback
* Description      :   Register view report callback with AppEngine.
* Parameters      :   ViewReportEventHandler handler - Handler for notifying the view report status.
* Returns           :   None.
*
*****************************************************************************/
void ENGAPIBillOnViewRegisterViewReportCallback(_in_ ViewReportEventHandler handler);

/*****************************************************************************
*
* Function Name :  BILLONVIEW_HandleStreamTransition
* Description      :  This function is responsible for retrieving the HEP properties & validating the different
*                         trigger conditions.
* Parameters      :  VIEW_REPORT_START_PLAY_DATA *view_report_pb_data - Structure that takes 
*                         input from streamstate module.
* Returns           :  XSTATUS - XSTATUS_OK if successful; XSTATUS_ERROR otherwise.
*
*****************************************************************************/
XSTATUS BILLONVIEW_HandleStreamTransition(_in_ STREAM_TYPE stream_type,
                              _in_ VIEW_REPORT_START_PLAY_DATA *view_report_pb_data);

/*****************************************************************************
*
* Function Name :  BILLONVIEW_HandleStreamNotifications
* Description      :  This function handles the different stream notifications from XTV.
* Parameters      :  XULONG xtv_event - Stream Event notified by XTV.
*                    XCONNECTION xconnection - xconnection of the playback.
*                    CONTEXT_ID context_id - Context ID coming from streamstate module.
*                    LOCATOR *xtv_locator - locator of currrent decoding event
* Returns           :  STATUS - OK if the event is handled correctly; FAILURE otherwise.
*
*****************************************************************************/
STATUS BILLONVIEW_HandleStreamNotifications(_in_ XULONG xtv_event, 
    _in_ XCONNECTION xconnection, _in_ CONTEXT_ID context_id, _in_ LOCATOR *xtv_locator);

/*****************************************************************************
*
* Function Name :  BILLONVIEW_ViewReportStatusHandler
* Description      :  This is the function registered to handle the CASM event for VIEW_REPORT_STATUS.
*                         If the view report is sent successfully, E_XCATALOG_PROP_REPORTED_VIEWED 
*                         property is updated to HEP_VIEW_REPORT_STATUS_REPORTED . Else, it is 
*                         updated with the appropriate error codes.
* Parameters      :  VIEW_REPORT_STATUS_DESC *payload- Payload returned by CASM.
* Returns           :  STATUS - OK if the event is handled correctly; FAILURE otherwise.
*
*****************************************************************************/
STATUS BILLONVIEW_ViewReportStatusHandler(_in_ VIEW_REPORT_STATUS_DESC *payload);

/*****************************************************************************
*
* Function Name : BILLONVIEW_HideAVComponentHandler
* Description   : Check and hide the AV components depending on the view report
*                      state & the event which triggered the call.
* Parameters    : CONTEXT_ID context_id, the context for which AV need to be blocked.
*                       BILL_ON_VIEW_EVENT bov_event
* Returns       : STATUS - OK, if success
*
*****************************************************************************/
STATUS BILLONVIEW_HideAVComponentHandler(_in_ BILL_ON_VIEW_EVENT bov_event, 
                                                     _in_ CONTEXT_ID context_id);

/*****************************************************************************
*
* Function Name :   BILLONVIEW_SendViewReport
* Description :   This API is called on the server STB. It sends the view report & caches the request
*                          per offer ID.
* Parameters :   LOCATOR *xtv_locator - Pointer to the locator of the event whose view report has
*                          to be sent.
* Returns : STATUS - OK if the view report is sent successfully; ERROR otherwise.
*
*****************************************************************************/
STATUS BILLONVIEW_SendViewReport(_in_ LOCATOR *xtv_locator);

#endif /* _BILLONVIEW_H_*/

