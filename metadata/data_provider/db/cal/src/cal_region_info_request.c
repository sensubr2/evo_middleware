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
*  File Name        : cal_region_info_request.c
*  Author           : Rohit Ballurgi
*  Originated       : 3/1/2013
*
*  Description      : Requests cmdc for region information
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#include "cal_region_info_req_internal.h"


#ifdef IP_CMDC_SI_CLIENT

/* List of properties expected in cmdc response */
#define CMDC_REGION_INFO_REQ_PROP_LIST {CMDC_API_PROPERTY_RELATED_SERVICE_OBJECT,\
                                        CMDC_API_PROPERTY_RELATED_SERVICE_S_SERVICE_ID,\
                                        CMDC_API_PROPERTY_RELATED_SERVICE_S_CLASSIFICATION_KEY,\
                                        CMDC_API_PROPERTY_RELATED_SERVICE_S_PAYLOAD,\
                                        CMDC_API_PROPERTY_REGION_OBJECT,\
                                        CMDC_API_PROPERTY_REGION_S_CATALOGUE_ID,\
                                        CMDC_API_PROPERTY_REGION_OBJECT_RELATED_SERVICE \
                                       }

/* Requestor chain */
static CMDC_REQUESTOR_CHAIN f_region_info_requestor[] = {CAL_REGION_INFO_REQUEST_Constructor,
                                                         CAL_REGION_INFO_REQUEST_Requestor,
                                                         CAL_REGION_INFO_REQUEST_SetFilterParams,
                                                         CAL_REGION_INFO_REQUEST_SetRequestParams,
                                                         CAL_REGION_INFO_REQUEST_SetConfigParams,
                                                         CAL_REGION_INFO_REQUEST_PerformRequest,
                                                         NULL
                                                         };

/* Set filter parameters */
static CMDC_REQUESTOR_CHAIN f_region_info_filter_requestor[] = {CAL_REGION_INFO_SET_FILTER_RegionId,
                                                                NULL
                                                               };


/****************************************************************************
*
*  Function Name : Cal_RegionInfoRequest   
*  Description   : Requesting region information from CMDC
*  Parameters    : none
*  Returns       : none
*    
*****************************************************************************/
void Cal_RegionInfoRequest(void)
{
    CAL_INFO_REQ cal_info_req;
    CAL_SESSION *cal_session = NULL;
    STATUS status = NOT_OK;

    ClearCalInfoReq(&cal_info_req);
	
    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_RegionInfoRequest", "Entry"));
        
    FrameRegionInfoRequest(&cal_info_req);

    status = RequestCalSessionObj(&cal_info_req, &cal_session);

    if(OK == status)
    {
        status = PostRegionInfoRequetToCal(cal_session->req_id);
    }    

    if(OK != status)
    {
        REGION_INFO_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "Cal_RegionInfoRequest", "Error: failed"));
    }
}

/****************************************************************************
*
*  Function Name : PostRegionInfoRequetToCal   
*  Description   : Post CAL_EV_REGION_INFO_REQUEST to cal task
*  Parameters    : [In] USHORT req_id
*  Returns       : STATUS
*    
*****************************************************************************/
static STATUS PostRegionInfoRequetToCal(USHORT req_id)
{
    STATUS ret_status = NOT_OK;
    PL_CAL_INFO_REQ pl_cal_info_req;

    pl_cal_info_req.cal_req_id = req_id;

    if(OS_NO_ERR == OSQEasyPost((void*)&pl_cal_info_req,
                                 sizeof(pl_cal_info_req),
                                 CAL_EV_QUEUE,
                                 OSGetTaskID(),
                                 GetCalTaskSourceId(),
                                 CAL_EV_REGION_INFO_REQUEST))
    {
        ret_status = OK;
    }                   

    return ret_status;
}

/****************************************************************************
*
*  Function Name : FrameRequest   
*  Description   : Frane region info request
*  Parameters    : [In] CAL_INFO_REQ *cal_info_req
*  Returns       : none
*    
*****************************************************************************/
static void FrameRegionInfoRequest(CAL_INFO_REQ *cal_info_req)
{
    memset((void*)cal_info_req, 0, sizeof(*cal_info_req));
    
    cal_info_req->synch = FALSE;
    
    /* Set request type, ULive01721935*/
    cal_info_req->req_type = REGION_INFO_REQ;

    cal_info_req->callback = NULL;
}

/****************************************************************************
*
*  Function Name : ActionRegionInfoRequest   
*  Description   : Cal handler for passing region info request to CMDC
*  Parameters    : [In] void *payload
*  Returns       : none
*    
*****************************************************************************/
void ActionRegionInfoRequest(void *payload)
{
    PL_CAL_INFO_REQ *plCalInfoReq = (PL_CAL_INFO_REQ *)payload ;
    CAL_SESSION *cal_session = NULL ;
    CAL_CMDC_REQUEST_CLASS cmdc_req_class = {0};

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionRegionInfoRequest", "Entry"));

    if(OK == GetCalSessionObjByReqId(plCalInfoReq->cal_req_id, &cal_session))
    {
        RegionInfoSetCmdcReqClass(&cmdc_req_class, cal_session);

        if(OK == CAL_PerformRegionInfoRequest(&cmdc_req_class))
        {
            UpdateCalSessionWithRequestHandles(cal_session, &cmdc_req_class);
        }
        else
        {
            REGION_INFO_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "ActionRegionInfoRequest", "Error: CAL_PerformRegionInfoRequest failed"));
            ReleaseCalSessionObj(cal_session);
        }        
    } 

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionRegionInfoRequest", "Exit"));    
}

/****************************************************************************
*
*  Function Name : CAL_PerformRegionInfoRequest   
*  Description   : Perform region info request
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : STATUS
*    
*****************************************************************************/
static STATUS CAL_PerformRegionInfoRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_REQUESTOR_CHAIN *region_info_requestor = f_region_info_requestor;
    UBYTE indx = 0;
    STATUS ret_status = OK;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_PerformRegionInfoRequest", "Entry"));

    while((NULL != region_info_requestor[indx])&&(OK == ret_status))
    {
        ret_status |= region_info_requestor[indx](this_request);
        indx++;        
    }

    if(OK != ret_status)
    {
        indx--;
        CAL_Release_Individual_Handles(this_request, (BYTE)indx);
    }

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_PerformRegionInfoRequest", "Exit ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_REGION_INFO_REQUEST_Constructor   
*  Description   : Initialse handles
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : OK
*    
*****************************************************************************/
static STATUS CAL_REGION_INFO_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    this_request->request_handle = CMDC_API_INVALID_HANDLE;
    this_request->prop_coll_req_handle = 0;

    return OK;    
}

/****************************************************************************
*
*  Function Name : CAL_REGION_INFO_REQUEST_Requestor   
*  Description   : Get CMDC request handle
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : STATUS
*    
*****************************************************************************/
static STATUS CAL_REGION_INFO_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_RequestHandle(this_request->client_handle, &(this_request->request_handle));

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_REGION_INFO_REQUEST_SetFilterParams   
*  Description   : Set CMDC filter params
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : STATUS
*    
*****************************************************************************/
static STATUS CAL_REGION_INFO_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = OK;
    CMDC_REQUESTOR_CHAIN *filter_requestor = f_region_info_filter_requestor;
    UBYTE indx = 0;

    while((NULL != filter_requestor[indx]) && (OK == ret_status))
    {    
        ret_status = filter_requestor[indx](this_request);
        indx++;
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_REGION_INFO_REQUEST_SetRequestParams   
*  Description   : Set request filter parameters
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : STATUS
*    
*****************************************************************************/
static STATUS CAL_REGION_INFO_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t property_collection[] = CMDC_REGION_INFO_REQ_PROP_LIST;

    cmdc_api_status = CMDC_API_Create_PropertyCollection(this_request->client_handle,
                                                         sizeof(property_collection)/sizeof(uint32_t),
                                                         property_collection,
                                                         &this_request->prop_coll_req_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name :  CAL_REGION_INFO_REQUEST_SetConfigParams   
*  Description   : Set request config parameters
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : STATUS
*    
*****************************************************************************/
static STATUS CAL_REGION_INFO_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Config_Params_t config_params = {0};

    memset((void*)&config_params, 0, sizeof(config_params));

    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_REGION_INFORMATION;
    config_params.prop_collection_handle = this_request->prop_coll_req_handle;
    config_params.prop_set_id = NULL;
    config_params.user_tag = this_request->user_tag;
    config_params.callback = this_request->callback;

    cmdc_api_status = CMDC_API_Configure_Request(this_request->request_handle,
                                                 CMDC_API_REQUEST_CONFIG_PARAMS,
                                                 (void*)&config_params);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_REGION_INFO_REQUEST_PerformRequest   
*  Description   : Perform request
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : STATUS
*    
*****************************************************************************/
static STATUS CAL_REGION_INFO_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Perform_Request(this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_REGION_INFO_SET_FILTER_RegionId   
*  Description   : Set region id as filter parameter
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : STATUS
*    
*****************************************************************************/
static STATUS CAL_REGION_INFO_SET_FILTER_RegionId(CAL_CMDC_REQUEST_CLASS *this_request)
{
    return CAL_SetFilterParam_RegionID(NULL, this_request);
}


/****************************************************************************
*
*  Function Name : UpdateCalSessionWithRequestHandles   
*  Description   : Updates cal session with cmdc request handles, to be refered 
*                  again once we get cmdc response
*  Parameters    : [In] CAL_SESSION *cal_session
*                  [In] CAL_CMDC_REQUEST_CLASS *cmdc_req_class
*  Returns       : none
*    
*****************************************************************************/
static void UpdateCalSessionWithRequestHandles(CAL_SESSION *cal_session,
                                               CAL_CMDC_REQUEST_CLASS *cmdc_req_class)
{
    cal_session->cmdc_req_handle = cmdc_req_class->request_handle;
    cal_session->prop_coll_handle = cmdc_req_class->prop_coll_req_handle;
}

/****************************************************************************
*
*  Function Name : RegionInfoSetCmdcReqClass   
*  Description   : Set cmdc request class parameters
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *cmdc_request_class
*                  [In] CAL_SESSION *cal_session)
*  Returns       : none
*    
*****************************************************************************/
static void RegionInfoSetCmdcReqClass(CAL_CMDC_REQUEST_CLASS *cmdc_request_class,
                                      CAL_SESSION *cal_session)
{
    cmdc_request_class->client_handle = (uint32_t)GetCmdcClientRegisteredHandle();
    cmdc_request_class->user_tag = (CMDC_API_UserTag)cal_session->cal_info_request.cal_req_id;
    cmdc_request_class->callback = CAL_CmdcRegionInfoResponseCb;
}
    
#endif /* IP_CMDC_SI_CLIENT */
