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
*  File Name        :
*  Author           : Deepika Kini
*  Originated       : 17/10/2012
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

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
/*Intermodule Includes*/
#include "coredbg.h"
#include "database.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "crcommon.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "sysutils.h"
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */

typedef void (*cal_immediate_search_handler)(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);

static void Immediate_Search_Group_Upid(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Immediate_Search_Group_UpidExpiry(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Immediate_Search_Group_SeriesID (CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Immediate_Search_Group_SeriesIDExpiry	 (CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);


static void Immediate_Search_Group_PushID (CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Immediate_Search_Group_PushIDExpiry	 (CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);

static void Immediate_Search_EventID(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Immediate_Search_ServiceRef(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Immediate_Search_StartTime(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Immediate_Search_Duration(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Immediate_Search_RelatedMaterial(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);

static void UpdateServicedata(CAL_CR_EVENT_DATA *cal_cr_event_data,  SERVICE_REF *service_ref);

static void Get_Individual_members(CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object, MEMORY_OBJECT *mem_obj, ULONG *limit_value);
static void Update_Event_data_Member(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object );


static cal_immediate_search_handler f_group_type_immd_search[]={Immediate_Search_EventID,
                                                                Immediate_Search_ServiceRef,
                                                                Immediate_Search_StartTime,
                                                                Immediate_Search_Duration,
                                                                Immediate_Search_RelatedMaterial,
                                                                Immediate_Search_Group_UpidExpiry,
                                                                Immediate_Search_Group_SeriesID,
                                                                Immediate_Search_Group_SeriesIDExpiry,
                                                                Immediate_Search_Group_PushID,
                                                                Immediate_Search_Group_PushIDExpiry,
                                                                NULL
                                                                };

/****************************************************************************
*
*  Function Name    :   Immediate_Search_EventID
*  Description      :   Extracts Event ID
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_EventID(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_value =0;

    cmdc_api_status = Get_PropertyInt(cal_cmdc_response_object->object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
                                        &int_value);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE) ;

    if (OK == ret_status)
    {
        cal_cr_event_data->event_id = int_value;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Immediate_Search_EventID", "Event id is %d", cal_cr_event_data->event_id));
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_ServiceRef
*  Description      :  Retrieves Service Ref
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_ServiceRef(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEMLOCATOR_Handle loc_servref = SYSTEMLOCATOR_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    SERVICE_REF service_ref = {0};

    cmdc_api_status = CMDC_API_Create_PropertyLocator(cal_cmdc_response_object->object_handle,
                                                        CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
                                                        0,
                                                        &num_result_elems,
                                                        &loc_servref);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {

        /* Get the Service Reference */
        (void)Cal_SystemLocatorGetDvbTriplet(loc_servref,&service_ref);

        UpdateServicedata(cal_cr_event_data, &service_ref);

        Cal_SystemLocatorDelete(loc_servref);

    }
}

/****************************************************************************
*
*  Function Name    :   UpdateServicedata
*  Description      :  Updates Service Data
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void UpdateServicedata(CAL_CR_EVENT_DATA *cal_cr_event_data,  SERVICE_REF *service_ref)
{

    cal_cr_event_data->service_id = service_ref->service_id;
    cal_cr_event_data->transport_stream_id = service_ref->transport_stream_id;
    cal_cr_event_data->original_network_id = service_ref->original_network_id;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateServicedata","Serv id [%d] Transport ID [%d] network id [%d]",
                cal_cr_event_data->service_id, cal_cr_event_data->transport_stream_id, cal_cr_event_data->original_network_id));
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_StartTime
*  Description      :   Retrieves Start Time
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_StartTime(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEMTIME_TIMEDATE systime_value = 0;
    uint32_t num_elem = 1;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Create_PropertyTime(cal_cmdc_response_object->object_handle,
                                        CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                        0,
                                        &num_elem,
                                        &systime_value);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        /*NOTE*/
        /*Ideally from server we have to get it in milliseconds as per spec. But we are getting in terms of seconds
          *Limitation with cmdc c */
        cal_cr_event_data->start_time.time = (ULONG)systime_value;
        cal_cr_event_data->start_time.milli = 0;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Immediate_Search_Duration"," Start Time is [%d]", cal_cr_event_data->start_time.time));
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Duration
*  Description      :   Retrieves Duration
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_Duration(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_elem = 1;
    uint32_t duration = 0;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyInt(cal_cmdc_response_object->object_handle,
                                                CMDC_API_PROPERTY_CONTENT_I_DURATION,
                                                0,
                                                &num_elem,
                                                &duration);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        cal_cr_event_data->duration = duration/1000 ;

        if (500 <= (duration%1000))
        {
            cal_cr_event_data->duration = cal_cr_event_data->duration + 1;
        }

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Immediate_Search_Duration"," Duration is [%d]", cal_cr_event_data->duration));
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_RelatedMaterial
*  Description      :   Extracts Material Objectl
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_RelatedMaterial(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    uint32_t num_elem = 1;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT sub_object = {0};

    cmdc_api_status = CMDC_API_Get_PropertyObject(cal_cmdc_response_object->object_handle,
                                                    CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,
                                                    0,
                                                    &num_elem,
                                                    &sub_object.object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        Immediate_Search_Group_Upid(cal_cr_event_data, &sub_object);
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Group_Upid
*  Description      :   Extarcts Upid
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_Group_Upid(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    uint32_t num_elem = 1;
    SYSTEMSTRING_Handle sys_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    UBYTE upid_buffer[CAL_MAX_UPID_LEN] = {0};
    ULONG actual_len = 0;
    UBYTE *sub_str = NULL;

    cmdc_api_status = CMDC_API_Create_PropertyString(cal_cmdc_response_object->object_handle,
                                                     CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER,
                                                     0,
                                                     &num_elem,
                                                     &sys_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        (void)memset(upid_buffer, 0, CAL_MAX_UPID_LEN);

        Cal_SystemStringGetBytes(sys_handle, upid_buffer, CAL_MAX_UPID_LEN, &actual_len);

        sub_str = (UBYTE*)strstr((const char*)upid_buffer, "~");
        if (NULL != sub_str)
        {
            cal_cr_event_data->ucrid = (XULONG)ConvertAsciiToUnsignedint(sub_str + 1);
        }

        /* ULive01498847: Cloned system string should be destroyed */
        Cal_SystemStringDestroy(sys_handle);
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Immediate_Search_Group_Upid"," Upid  is [%d]", cal_cr_event_data->ucrid));
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Group_UpidExpiry
*  Description      :   Extarcts Upid Expiry
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_Group_UpidExpiry(CAL_CR_EVENT_DATA * cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT * cal_cmdc_response_object)
{
    uint32_t num_elem = 1 ;
    SYSTEMTIME_TIMEDATE systime = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Create_PropertyTime(cal_cmdc_response_object->object_handle,
                                        CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,
                                        0,
                                        &num_elem,
                                        &systime);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        cal_cr_event_data->upid_exp_time.time = (ULONG)systime;
        cal_cr_event_data->upid_exp_time.milli = 0;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Immediate_Search_Group_UpidExpiry"," Upid Exp  is [%d]", cal_cr_event_data->upid_exp_time.time));
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Group_SeriesID
*  Description      :   Extracts Series Id
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_Group_SeriesID (CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    uint32_t num_elem = 1;
    uint32_t value = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyInt(cal_cmdc_response_object->object_handle,
                                                CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                                0,
                                                &num_elem,
                                                &value);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        cal_cr_event_data->series_id = (USHORT)value;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Immediate_Search_Group_SeriesID"," Series Id  is [%d]",cal_cr_event_data->series_id ));
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Group_SeriesIDExpiry
*  Description      :   Extracts Series ID Expiry
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_Group_SeriesIDExpiry(CAL_CR_EVENT_DATA * cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT * cal_cmdc_response_object)
{
    uint32_t num_value = 1;
    SYSTEMTIME_TIMEDATE systime = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Create_PropertyTime(cal_cmdc_response_object->object_handle,
                                                    CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,
                                                    0,
                                                    &num_value,
                                                    &systime);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        cal_cr_event_data->series_exp_time.time = (ULONG)systime;
        cal_cr_event_data->series_exp_time.milli = 0;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Immediate_Search_Group_SeriesIDExpiry"," Series Id Exp is [%d]",systime));
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Group_PushID
*  Description      :   Extarcts Push ID
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_Group_PushID (CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    uint32_t num_elem = 1;
    uint32_t value = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyInt(cal_cmdc_response_object->object_handle,
                                                CMDC_API_PROPERTY_CONTENT_I_PUSH_ID,
                                                0,
                                                &num_elem,
                                                &value);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        cal_cr_event_data->push_id = value;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Immediate_Search_Group_SeriesID"," Push Id  is [%d]",cal_cr_event_data->push_id));
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Group_PushIDExpiry
*  Description      :   Extracts Push ID Expiry
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Immediate_Search_Group_PushIDExpiry(CAL_CR_EVENT_DATA * cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT * cal_cmdc_response_object)
{
    uint32_t num_value = 1;
    SYSTEMTIME_TIMEDATE systime = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Create_PropertyTime(cal_cmdc_response_object->object_handle,
                                                    CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME,
                                                    0,
                                                    &num_value,
                                                    &systime);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        cal_cr_event_data->push_exp_time.time = (ULONG)systime;
        cal_cr_event_data->push_exp_time.milli = 0;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Immediate_Search_Group_SeriesIDExpiry"," Push Id Exp is [%d]",systime));
    }
}

/****************************************************************************
*
*  Function Name    :   Immediate_Search_Response
*  Description      :   Retrieves COntent Object
*  Parameters       :
*  Returns          :  Ok/NOT_OK
*
*****************************************************************************/
STATUS Immediate_Search_Response (CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object, MEMORY_OBJECT *mem_obj, ULONG *count)
{
    uint32_t num_elem = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyCount(cal_cmdc_response_object->response_handle,
                                                CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                &num_elem);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        *count = (num_elem > CMDC_MAX_NUM_GROUP_EVENTS) ? CMDC_MAX_NUM_GROUP_EVENTS: num_elem;

        Get_Individual_members(cal_cmdc_response_object, mem_obj, count);
    }
    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   RetrieveCridInfo
*  Description      :   Visitor chain for retrieving Crid Info
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Get_Individual_members(CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object, MEMORY_OBJECT *mem_obj, ULONG *limit_value)
{
    ULONG indx = 0;
    uint32_t num_elem = 1;
    CAL_CR_EVENT_DATA *cal_cr_event_data = NULL;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG actual_count = 0;

    cal_cr_event_data = mem_obj->ptr;

    for (indx=0; indx < *limit_value; indx++)
    {
        cmdc_api_status = CMDC_API_Get_PropertyObject(cal_cmdc_response_object->response_handle,
                                                        CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                        indx,
                                                        &num_elem,
                                                        &cal_cmdc_response_object->object_handle);

        GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

        if (OK == ret_status)
        {
            Update_Event_data_Member(cal_cr_event_data, cal_cmdc_response_object);
            cal_cr_event_data ++;
            actual_count++;
        }

        num_elem = 1;
    }

    *limit_value = actual_count;
}

/****************************************************************************
*
*  Function Name    :   Update_Event_data_Member
*  Description      :   Visitor chain for retrieving Immediate Search data Members
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Update_Event_data_Member(CAL_CR_EVENT_DATA *cal_cr_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object )
{
    cal_immediate_search_handler *visitor_handler = f_group_type_immd_search;

    while (NULL != *visitor_handler)
    {
        (*visitor_handler++)(cal_cr_event_data, cal_cmdc_response_object);
    }
}
