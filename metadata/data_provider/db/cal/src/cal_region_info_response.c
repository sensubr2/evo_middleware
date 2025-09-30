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
*  File Name        : cal_region_info_response.c
*  Author           : Rohit Ballurgi
*  Originated       : 3/1/2013
*
*  Description      : Parse CMDC response for region information request
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#include "cal_region_info_resp_internal.h"

#ifdef IP_CMDC_SI_CLIENT

#define NUM_OF_DIGITS_IN_CMDC_LINK_TYPE (2)

/* Global structure, which stores linkage descriptors obtained from CMDC */
/* This will be initialised during cal init */
RELATED_SERVICE_LIST g_linkage_service_list;

static CMDC_REGION_INFO_RESP_CHAIN f_region_info_resp_chain[] = {CAL_REGION_INFO_RESP_CmdcServiceId,
                                                                 CAL_REGION_INFO_RESP_ClassificationKey,
                                                                 NULL
                                                                };


/****************************************************************************
*
*  Function Name : InitLinkageServiceList
*  Description   : Initialize g_linkage_service_list
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void InitLinkageServiceList(void)
{
    memset((void*)&g_linkage_service_list, 0, sizeof(g_linkage_service_list));
}

/****************************************************************************
*
*  Function Name : ResetLinkageServiceList
*  Description   : Reset g_linkage_service_list
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
static void ResetLinkageServiceList(void)
{
    ULONG serv_indx = 0;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ResetLinkageServiceList", "Resetting linkage service list"));

    for(serv_indx = 0; serv_indx < g_linkage_service_list.num_related_services; serv_indx++)
    {
        ReleaseMemory(&(g_linkage_service_list.service_list[serv_indx].cmdc_service_id));
        ReleaseMemory(&(g_linkage_service_list.service_list[serv_indx].classification_key));
    }

    InitLinkageServiceList();
}

/****************************************************************************
*
*  Function Name : UpdateLinkageServiceList
*  Description   : Update g_linkage_service_list with new data arrived
*  Parameters    : [In] RELATED_SERVICE_LIST *related_serv_list
*  Returns       : none
*
*****************************************************************************/
static void UpdateLinkageServiceList(RELATED_SERVICE_LIST *related_serv_list)
{
    UBYTE err = OS_TIMEOUT;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateLinkageServiceList", "Updating linkage service list"));

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        /* Reset lankage service list structures */
        ResetLinkageServiceList();

        memcpy((void*)&g_linkage_service_list,
            (void*)related_serv_list,
            sizeof(g_linkage_service_list));

        SERVICE_LIST_SEM_POST();
    }
}

/****************************************************************************
*
*  Function Name : Cal_GetRelatedServiceInfo
*  Description   : Gets linkage descriptor from CAL
*  Parameters    : [In]     UBYTE linkage_type
*                  [In/Out] USHORT *num_linkage_desc_info
*                  [Out]    LINKAGE_DESC_INFO *linkage_desc_info
*  Returns       : STATUS
*
*****************************************************************************/
STATUS Cal_GetRelatedServiceInfo(UBYTE linkage_type,
                                 USHORT *num_linkage_desc_info,
                                 LINKAGE_DESC_INFO *linkage_desc_info)
{
    STATUS ret_status = NOT_OK;
    UBYTE indx = 0;
    UBYTE temp_linkage_type = 0;
    UBYTE err = OS_TIMEOUT;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetRelatedServiceInfo", "Entry"));

     /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        for(indx = 0; indx < g_linkage_service_list.num_related_services; indx++)
        {
            /* Get linkage type from classification key string */
            temp_linkage_type = MapClassificationKeyToLinkageType(&(g_linkage_service_list.service_list[indx].classification_key));

            if(linkage_type == temp_linkage_type)/* Match linkage types */
            {
                /* Get corresponding linkage service as indicated by CMDC */
                ret_status = GetLinkageService(&(linkage_desc_info->linkage_service),
                                           &(g_linkage_service_list.service_list[indx].cmdc_service_id));

                if(OK == ret_status)
                {
                    *num_linkage_desc_info = 1; /* Currently we support only one descriptor from CAL */
                }

                break;
            }

            temp_linkage_type = 0;
        }

        SERVICE_LIST_SEM_POST();
    }
    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetRelatedServiceInfo", "Exit ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : GetLinkageService
*  Description   : Get linkage service
*  Parameters    : [Out] SERVICE_REF *service_ref,
*                  [In]  MEMORY_OBJECT *service_id_object
*  Returns       : STATUS
*
*****************************************************************************/
/*Semaphore Protection is done in the caller context */
static STATUS GetLinkageService(SERVICE_REF *service_ref,
                                MEMORY_OBJECT *service_id_object)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS int_status = DP_API_STATUS_NOT_OK;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetLinkageService", "Entry"));

    if(NULL != service_id_object->ptr)
    {
        int_status = DBS_DB_GetCMDCServiceRef(service_ref,(UBYTE *)service_id_object->ptr);
        ret_status = (DP_API_STATUS_OK == int_status) ? OK : NOT_OK;
    }

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetLinkageService", "ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : MapClassificationKeyToLinkageType
*  Description   : Extracts linkage type from classification string
*  Parameters    : [In] MEMORY_OBJECT *classification_key
*  Returns       : UBYTE linkage_type
*
*****************************************************************************
*  DVB Linkages
*  DVB defines the concept of a linkage descriptor to associate special functions
*  to a service within the scope of the referencing entity.
*  The namespace used when representing DVB linkages is:
*  namespace : "urn:nnds:uhe:dvb:link"
*  The linkage type is appended to this namespace to form the classification:
*  classification : <prefix>+":"+<pds>+":"+<type>
*  where:
*  <prefix>="urn:nnds:uhe:dvb:link"
*  <pds>=PRIVATE_DATA_SPECIFIER represented as 8 hexadecimal digits
*  <type>=LINK_TYPE represented as 2 hexadecimal digits
*
*  e.g.
*       urn:nnds:uhe:dvb:link:00006001:D0
*
******************************************************************************/
static UBYTE MapClassificationKeyToLinkageType(MEMORY_OBJECT *classification_key)
{
    UBYTE linkage_type = 0;
    UBYTE offset = 0;

    if(NULL != classification_key->ptr)
    {
        /* Only last two digits(hex) in classification key string represents linkage
        type(excluding null character) details given above */
        offset = ((UBYTE)classification_key->size - (NUM_OF_DIGITS_IN_CMDC_LINK_TYPE + 1));

        linkage_type = (UBYTE)strtol(((const char *)classification_key->ptr + offset), NULL, 16);/* 16 is base value for hexdecimal numbering system */
    }

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MapClassificationKeyToLinkageType", "linkage_type %u", linkage_type));

    return linkage_type;
}

/****************************************************************************
*
*  Function Name : CAL_CmdcRegionInfoResponseCb
*  Description   : Callback function for region information request to CMDCv2,
*                  called in cmdc context
*  Params        : [IN] CMDC_API_Notify_Response_t *response
*  Returns       : none
*
*****************************************************************************/
void CAL_CmdcRegionInfoResponseCb(CMDC_API_Notify_Response_t *response)
{
    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_CmdcRegionInfoResponseCb", "CAL_EV_REGION_INFO_RESPONSE"));

    PostPayloadToCAL(response, CAL_EV_REGION_INFO_RESPONSE);
}

/****************************************************************************
*
*  Function Name : ActionRegionInfoResponse
*  Description   : Collect response from cmdc for region information request
*                  then parse it.
*  Parameters    : [In] void *payload
*  Returns       : none
*
*****************************************************************************/
void ActionRegionInfoResponse(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_OBJECT response_object = {0};
    CAL_CMDC_RESPONSE_PL *cmdc_response_payload = payload;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionRegionInfoResponse", "Entry"));

    if(OK == RetrieveCMDCResponseHandle(&cal_session, cmdc_response_payload))
    {
        response_object.response_handle = cmdc_response_payload->response_handle;

        if(OK != CAL_RESPONSE_RegionInfo(&response_object))
        {
            REGION_INFO_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "ActionRegionInfoResponse", "Error: in parsing response"));
        }
    }

    CalSession_free(cal_session, cmdc_response_payload);

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionRegionInfoResponse", "Exit"));
}

/****************************************************************************
*
*  Function Name : CAL_RESPONSE_RegionInfo
*  Description   : Parse cmdc region information response
*  Parameters    : [In] CAL_CMDC_RESPONSE_OBJECT *current_response
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_RESPONSE_RegionInfo(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    STATUS ret_status = NOT_OK;
    RELATED_SERVICE_LIST related_serv_list;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_RESPONSE_RegionInfo", "Entry"));

    memset((void*)&related_serv_list, 0, sizeof(related_serv_list));

    /* Region object handle is required, in order to get list of linkage service list */
    ret_status = GetRegionObjectHandle(current_response);

    if(OK == ret_status)
    {
        ret_status = RetrieveRelatedServiceList(current_response, &related_serv_list);

        /* Update Linkage Service list structures */
        UpdateLinkageServiceList(&related_serv_list);
    }

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_RESPONSE_RegionInfo", "Exit ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : RetrieveRelatedServiceList
*  Description   : Retrieve related service list
*  Parameters    : [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*                  [Out] RELATED_SERVICE_LIST *related_serv_list)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS RetrieveRelatedServiceList(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                         RELATED_SERVICE_LIST *related_serv_list)
{
    ULONG num_related_services = 0;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    ULONG serv_indx = 0;

    cmdc_api_status = CMDC_API_Get_PropertyCount(current_response->object_handle,
                                                 CMDC_API_PROPERTY_REGION_OBJECT_RELATED_SERVICE,
                                                 (uint32_t*)&num_related_services);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveRelatedServiceList", " num_related_services %u", num_related_services));

    while((OK == ret_status)&&
          (serv_indx < num_related_services)&&
          (serv_indx < MAX_RELATED_SERVICES))
    {
        ret_status = RetrieveRelatedServiceObject(current_response, serv_indx, related_serv_list);

        serv_indx++;
    }

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveRelatedServiceList", "ret_status 0x%x", ret_status));

    return ret_status;
}


/****************************************************************************
*
*  Function Name : RetrieveRelatedServiceObject
*  Description   : Retriev one service details
*  Parameters    : CAL_CMDC_RESPONSE_OBJECT *current_response
*                  ULONG indx,
*                  RELATED_SERVICE_LIST *related_serv_list)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS RetrieveRelatedServiceObject(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                           ULONG indx,
                                           RELATED_SERVICE_LIST *related_serv_list)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT sub_object = {0};
    uint32_t num_result_elems = 1;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveRelatedServiceObject", "Entry"));

    cmdc_api_status = CMDC_API_Get_PropertyObject(current_response->object_handle,
                                                  CMDC_API_PROPERTY_REGION_OBJECT_RELATED_SERVICE,
                                                  indx,
                                                  &num_result_elems,
                                                  &(sub_object.object_handle));

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        ret_status = RegionInfoResponseChain(&sub_object, related_serv_list);
    }

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveRelatedServiceObject", "Exit ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : RegionInfoResponseChain
*  Description   : Extracts response properties for one service
*  Parameters    : [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*                  [Out] RELATED_SERVICE_LIST *related_serv_list)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS RegionInfoResponseChain(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                       RELATED_SERVICE_LIST *related_serv_list)
{
    CMDC_REGION_INFO_RESP_CHAIN *region_info_resp_chain = f_region_info_resp_chain;
    UBYTE indx = 0;
    STATUS ret_status = OK;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RegionInfoResponseChain", "Entry"));

    while((NULL != region_info_resp_chain[indx]) && (OK == ret_status))
    {
        ret_status = region_info_resp_chain[indx](current_response, related_serv_list);
        indx++;
    }

    IncreamentNumberOfServicesParsed(related_serv_list, ret_status);

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RegionInfoResponseChain", "Exit ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : MarkRelatedServList
*  Description   : Increament number of services parsed
*  Parameters    : [Out] RELATED_SERVICE_LIST *related_serv_list
*                  [In]  STATUS status)
*  Returns       : none
*
*****************************************************************************/
static void IncreamentNumberOfServicesParsed(RELATED_SERVICE_LIST *related_serv_list,
                                             STATUS status)
{
    RELATED_SERVICE_INFO *p_related_serv = NULL;

    if(OK == status)
    {
        (related_serv_list->num_related_services)++;

        REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IncreamentNumberOfServicesParsed", "num_related_services %u", (related_serv_list->num_related_services)));
    }
    else
    {
        REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IncreamentNumberOfServicesParsed", "Release buffers"));

        p_related_serv = &(related_serv_list->service_list[related_serv_list->num_related_services]);
        ReleaseMemory(&(p_related_serv->cmdc_service_id));
        ReleaseMemory(&(p_related_serv->classification_key));
    }
}

/****************************************************************************
*
*  Function Name : CAL_REGION_INFO_RESP_CmdcServiceId
*  Description   : Extracts cmdc service id
*  Parameters    : [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*                  [Out] RELATED_SERVICE_LIST *related_serv_list)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_REGION_INFO_RESP_CmdcServiceId(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                 RELATED_SERVICE_LIST *related_serv_list)
{
    SYSTEMSTRING_Handle str_servid = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    RELATED_SERVICE_INFO *p_related_serv = NULL;
    ULONG actual_len = 0;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_REGION_INFO_RESP_CmdcServiceId", "Entry"));

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_RELATED_SERVICE_S_SERVICE_ID,
                                                     0,
                                                     &num_result_elems,
                                                     &str_servid);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if(OK == ret_status)
    {
        /* Pointer to destination */
        p_related_serv = &(related_serv_list->service_list[related_serv_list->num_related_services]);

        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        p_related_serv->cmdc_service_id.size = (GetSystemStringByteLength(str_servid) + 1);

        if(OK == (ret_status = RequestMemory(&(p_related_serv->cmdc_service_id))))
        {
            ret_status = Cal_SystemStringGetBytes(str_servid,
                                                  p_related_serv->cmdc_service_id.ptr,
                                                  p_related_serv->cmdc_service_id.size,
                                                  &actual_len);

            REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CAL_REGION_INFO_RESP_CmdcServiceId","actual_len %u cmdc_service_id %s", actual_len, p_related_serv->cmdc_service_id.ptr));
        }

        Cal_SystemStringDestroy(str_servid);
    }

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_REGION_INFO_RESP_CmdcServiceId", "Exit ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CAL_REGION_INFO_RESP_ClassificationKey
*  Description   : Extract classification key
*  Parameters    : [In]  CAL_CMDC_RESPONSE_OBJECT *current_response
*                  [Out] RELATED_SERVICE_LIST *related_serv_list)
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS CAL_REGION_INFO_RESP_ClassificationKey(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                     RELATED_SERVICE_LIST *related_serv_list)
{
    SYSTEMSTRING_Handle str_classification_key = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    RELATED_SERVICE_INFO *p_related_serv = NULL;
    ULONG actual_len = 0;

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_REGION_INFO_RESP_ClassificationKey", "Entry"));

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_RELATED_SERVICE_S_CLASSIFICATION_KEY,
                                                     0,
                                                     &num_result_elems,
                                                     &str_classification_key);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if(OK == ret_status)
    {
        /* Pointer to destination */
        p_related_serv = &(related_serv_list->service_list[related_serv_list->num_related_services]);

        p_related_serv->classification_key.size = (GetSystemStringByteLength(str_classification_key) + 1);

        if(OK == (ret_status = RequestMemory(&(p_related_serv->classification_key))))
        {
            ret_status = Cal_SystemStringGetBytes(str_classification_key,
                                                  p_related_serv->classification_key.ptr,
                                                  p_related_serv->classification_key.size,
                                                  &actual_len);

            REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_REGION_INFO_RESP_ClassificationKey", "actual_len %u classification_key %s",actual_len,p_related_serv->classification_key.ptr));
        }

        Cal_SystemStringDestroy(str_classification_key);
    }

    REGION_INFO_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_REGION_INFO_RESP_ClassificationKey", "Exit ret_status 0x%x", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name : GetRegionObjectHandle
*  Description   : Gets region object handle from cmdc response
*  Parameters    : [In] CAL_CMDC_RESPONSE_OBJECT *current_response
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS GetRegionObjectHandle(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_result_elems = 0;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyCount(current_response->response_handle,
                                                 CMDC_API_PROPERTY_REGION_OBJECT,
                                                 &num_result_elems);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if((OK == ret_status)&&(1 == num_result_elems))
    {/* We expect only one result elemnt here */
        cmdc_api_status = CMDC_API_Get_PropertyObject(current_response->response_handle,
                                                        CMDC_API_PROPERTY_REGION_OBJECT,
                                                          1,
                                                        &num_result_elems,
                                                        &current_response->object_handle);

        GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

        if(1 != num_result_elems)
        {
            ret_status = NOT_OK;
        }
    }

    return ret_status;
}

#endif /* IP_CMDC_SI_CLIENT */

