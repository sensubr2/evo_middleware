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
*  Author           :
*  Originated       : 31/7/2012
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
/* Supress warnings from header file */
/*lint -e19 -e10*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>
/* General includes */
#include "type.h"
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
#include "apidbm.h"
#include "apievent.h"

/*Intermodule Includes*/
#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "systemtime.h"
#include "cmdc_property.h"
#include "cmdc_api_common.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"

/*Intramodule Includes*/
#include "cal_util.h"
#include "cal_cmdc_common_pb.h"
#include "cal.h"
/*lint +e19 +e10*/


/* CQ1266623 */
extern BOOLEAN bServiceListAcquiredOnBootup;
extern OS_EVENT* GetDestinationAppQueue(void);
typedef STATUS (*SI_RESPONSE_Handlers)(SERVICE_LIST *current_service,
                                               CAL_CMDC_RESPONSE_OBJECT * current_response);

typedef void (*SI_RESPONSE_Genre)(SERVICE_LIST *current_service,
                                               CAL_CMDC_RESPONSE_OBJECT * current_response,
                                               uint32_t indx);

static STATUS  SI_RESPONSE_ServiceName(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS  SI_RESPONSE_CMDCServiceID(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_ServiceDescription(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_ServiceProvider(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_REPONSE_LogicalChannelNum(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_REPONSE_RunningStatus(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_DRMProtected(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_EitSc(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_EitPf(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_ServiceType(SERVICE_LIST *current_service,
                                                   CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_ServiceRef(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_ServiceGenre(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static void SI_Response_ServiceGenre_id(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                  uint32_t indx);

static void SI_RESPONSE_Genre_Handler(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                  uint32_t indx);

static STATUS Retrieve_DeliveryData(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response);

static CAL_SERVICE_DELIVERY_TYPE GetDeliveryType(ULONG int_prop_data);

static MULTICAST_ADDR_TYPE GetMulticastAddrType(ULONG int_prop_data);

static STATUS SI_RESPONSE_ServiceDelivery(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_Abr_ServiceURI(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_Abr_AbrMode(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_Abr_ServiceRestartType(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_Abr_ServiceRestartWindow(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_Multicast_AddrType(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_Multicast_GroupAddress(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_Multicast_Port(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS SI_RESPONSE_Get_ServiceDelivery_type(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS ServiceListTraverse(CAL_CMDC_RESPONSE_OBJECT * current_response, USHORT serv_index);

static STATUS SATServiceListTraverse(CAL_CMDC_RESPONSE_OBJECT * current_response, USHORT serv_index);

static void NotifyAppServiceListAcquired(void);

static void ProcessServiceList(CAL_CMDC_RESPONSE_OBJECT * current_response,
                               uint32_t num_result_elems,
                               CAL_SESSION *cal_session);

static void NotifyServiceListAcquisition(void);


static USHORT RetrieveServiceList(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                  uint32_t num_result_elems,
                                  CAL_SESSION *cal_session);

static STATUS ServiceObject_Default_Function(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS ServiceObject_AbrDelivery(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response);

static STATUS ServiceObject_MulticastDelivery(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response);

static BOOLEAN IsServiceListAcquired(CAL_CMDC_RESPONSE_OBJECT * current_response,CAL_SESSION *cal_session);

static void UpdateServiceLocator(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                 CAL_SESSION *cal_session);

static void NotifyServiceList(CAL_SESSION *cal_session);

static void  ProceedNextServiceListRequest(CAL_CMDC_RESPONSE_OBJECT * current_response, CAL_SESSION *cal_session);

static void CalUpdateSIDataBase(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                 uint32_t num_result_elems,
                                 CAL_SESSION *cal_session);

static void GetServiceLocator(CAL_CMDC_RESPONSE_OBJECT * current_response, CAL_SESSION *cal_session);

static void ClearServiceListSlotOnFailure(SERVICE_LIST *current_service);

/*Last entry in the delegate handler is NULL which is used as default value*/
static SI_RESPONSE_Handlers f_cmdc_sat_si_response[] = {
                                                    SI_RESPONSE_ServiceRef,
                                                    SI_RESPONSE_CMDCServiceID,
                                                    NULL
                                                    };

static SI_RESPONSE_Handlers f_cmdc_si_response[] = {
                                                    SI_RESPONSE_ServiceDelivery,
                                                    SI_RESPONSE_ServiceRef,
                                                    SI_RESPONSE_CMDCServiceID,
                                                    SI_RESPONSE_ServiceName,
                                                    SI_RESPONSE_ServiceDescription,
                                                    SI_RESPONSE_ServiceProvider,
                                                    SI_REPONSE_LogicalChannelNum,
                                                    SI_REPONSE_RunningStatus,
                                                    SI_RESPONSE_DRMProtected,
                                                    SI_RESPONSE_EitSc,
                                                    SI_RESPONSE_EitPf,
                                                    SI_RESPONSE_ServiceType,
                                                    SI_RESPONSE_ServiceGenre,
                                                    NULL
                                                    };

static SI_RESPONSE_Handlers f_cmdc_ServiceObject_AbrDelivery[] = {
                                                        SI_RESPONSE_Abr_ServiceURI,
                                                        SI_RESPONSE_Abr_AbrMode,
                                                        SI_RESPONSE_Abr_ServiceRestartType,
                                                        SI_RESPONSE_Abr_ServiceRestartWindow,
                                                        NULL
                                                        };

static SI_RESPONSE_Handlers f_cmdc_ServiceObject_MulticastDelivery[] = {
                                SI_RESPONSE_Multicast_AddrType,
                                SI_RESPONSE_Multicast_GroupAddress,
                                SI_RESPONSE_Multicast_Port,
                                NULL
                                };

static SI_RESPONSE_Genre f_cmdc_service_genre[] = {
                                SI_Response_ServiceGenre_id,
                                NULL
                                };


static SI_RESPONSE_Handlers f_cmdc_type_delegate_handler[]={
                                ServiceObject_Default_Function,
                                ServiceObject_AbrDelivery,
                                ServiceObject_Default_Function,
                                ServiceObject_Default_Function,
                                ServiceObject_MulticastDelivery,
                                };

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceName
 *  Description   : Retrieves Service Name
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceName(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEMSTRING_Handle str_servname = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_SERVICE_S_NAME,
                                                     0,
                                                     &num_result_elems,
                                                     &str_servname);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {

        /* Get service name */
        (void)Cal_UTF_SystemStringGetBytes(str_servname,
                                         &current_service->service_name[0],
                                         MAX_SERVICE_NAME,
                                         &current_service->service_name_len);

        Cal_SystemStringDestroy(str_servname);
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "SI_RESPONSE_ServiceName",
                 "service_name %s",
                 current_service->service_name));


    }
    return OK;
}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_CMDCServiceID
 *  Description   : Retrieves CMDC Service ID
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_CMDCServiceID(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEMSTRING_Handle str_servid = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    ULONG actual_len = 0;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_SERVICE_S_ID,
                                                     0,
                                                     &num_result_elems,
                                                     &str_servid);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {
        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        current_service->cmdc_service_id.size = (GetSystemStringByteLength(str_servid) + 1);

        if(OK == (ret_status = RequestMemory(&(current_service->cmdc_service_id))))
        {/* This memory will be freed only during service list update */
            ret_status = Cal_SystemStringGetBytes(str_servid,
                                     current_service->cmdc_service_id.ptr,
                                     current_service->cmdc_service_id.size,
                                     &actual_len);
            /*The memory needs to be  freed if the call fails and this needs
            to be taken care if another  parameter is added as mandatory
            paramaeter if called after cmdc_Service_id*/
            if (ret_status !=OK)
            {
                (void)ReleaseMemory(&(current_service->cmdc_service_id));
            }
            else
            {
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_CMDCServiceID","actual_len %u cmdc_service_id %s",actual_len,current_service->cmdc_service_id.ptr));
            }

        }

        Cal_SystemStringDestroy(str_servid);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_CMDCServiceID", "Status = [%d]",ret_status));
    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceDescription
 *  Description   : Retrieves Service Description
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceDescription(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEMSTRING_Handle str_servdesc = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_SERVICE_S_DESCRIPTION,
                                                     0,
                                                     &num_result_elems,
                                                     &str_servdesc);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {

        (void)Cal_UTF_SystemStringGetBytes(str_servdesc,
                                     &current_service->service_description[0],
                                     MAX_SERVICE_DESC_LEN,
                                     &current_service->desc_length);

        Cal_SystemStringDestroy(str_servdesc);

    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceProvider
 *  Description   : Retrieves Service Provider
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceProvider(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEMSTRING_Handle str_servprov = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status= CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_SERVICE_S_PROVIDER,
                                                     0,
                                                     &num_result_elems,
                                                     &str_servprov);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {

        (void)Cal_UTF_SystemStringGetBytes(str_servprov,
                                 &current_service->service_provider[0],
                                 MAX_SERVICE_PROVIDER_NAME_LEN,
                                 &current_service->service_provider_name_length);

        Cal_SystemStringDestroy(str_servprov);
    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_REPONSE_LogicalChannelNum
 *  Description   : Retrieves Logical Channel Number
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REPONSE_LogicalChannelNum(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    ULONG int_prop_data = 0;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status= CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                          CMDC_API_PROPERTY_SERVICE_I_LOGICAL_CHANNEL_NUM,
                                          &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {

        current_service->pseudo_chan_no = int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SI_REPONSE_LogicalChannelNum",
                    "pseudo_chan_no %u",
                    current_service->pseudo_chan_no));

    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_REPONSE_RunningStatus
 *  Description   : Retrieves Running Status
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REPONSE_RunningStatus(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(current_response->object_handle,
                                          CMDC_API_PROPERTY_SERVICE_B_RUNNING_STATUS,
                                          &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {
       current_service->service_info.running_status = (UBYTE)bool_prop_data;
    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_DRMProtected
 *  Description   : Retrieves DRM Protection Status
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_DRMProtected(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(current_response->object_handle,
                                          CMDC_API_PROPERTY_SERVICE_B_DRM_PROTECTED,
                                          &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {
        current_service->service_info.free_ca_mode = (UBYTE)bool_prop_data;
    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_EitSc
 *  Description   : Retrieves eitsc flag
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_EitSc(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(current_response->object_handle,
                                          CMDC_API_PROPERTY_SERVICE_B_SCHEDULE_AVAILABLE,
                                          &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {
        current_service->service_info.eitsc_flag = (UBYTE)bool_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_EitSc", "eitsc_flag = [%d]",current_service->service_info.eitsc_flag));

    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_EitPf
 *  Description   : Retrieves eitpf flag
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_EitPf(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(current_response->object_handle,
                                          CMDC_API_PROPERTY_SERVICE_B_NOW_NEXT_AVAILABLE,
                                          &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {
        current_service->service_info.eitpf_flag = (UBYTE)bool_prop_data;
    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceType
 *  Description   : Retrieves service Type
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceType(SERVICE_LIST *current_service,
                                                   CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEMSTRING_Handle str_servtype = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_SERVICE_S_TYPE,
                                                     0,
                                                     &num_result_elems,
                                                     &str_servtype);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {
        current_service->service_type = Cal_SystemStringGetInteger(str_servtype);

        Cal_SystemStringDestroy(str_servtype);
    }
    return OK;
}
/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceDelivery
 *  Description   : Retrieves service Delivery
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceDelivery(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    CAL_CMDC_RESPONSE_OBJECT sub_object = {0};
    STATUS ret_status = NOT_OK;
    uint32_t num_result_elems = 1;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

#ifndef ENABLE_MEDIA_GATEWAY_CLIENT
    /*
     * Service deleivery is not required for IP Client, as URI is framed by using service ref for streaming
     * we need to see how we are going to handle this when we get service list from MGW using CMDC.
     */
    cmdc_api_status = CMDC_API_Get_PropertyObject(current_response->object_handle,
                                                  CMDC_API_PROPERTY_SERVICE_OBJECT_SERVICE_DELIVERY,
                                                  0,
                                                  &num_result_elems,
                                                  &sub_object.object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {
        ret_status = SI_RESPONSE_Get_ServiceDelivery_type(current_service, &sub_object);

        if (OK == ret_status)
        {
            ret_status = Retrieve_DeliveryData(current_service, &sub_object);
        }

    }
#else
	sub_object = sub_object;
	num_result_elems = num_result_elems;
	cmdc_api_status = cmdc_api_status;

    ret_status = OK;
#endif /* !ENABLE_MEDIA_GATEWAY_CLIENT */
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_ServiceDelivery", "Status = [%d]",ret_status));
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : Retrieve_DeliveryData
 *  Description   : Calls the Visitor List based on delivery type
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS Retrieve_DeliveryData(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    STATUS status = NOT_OK;

    status = (*f_cmdc_type_delegate_handler[current_service->service_delivery.del_type]) (current_service, current_response) ;

    return status;
}

static STATUS ServiceObject_Default_Function(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    CAL_MSG_L2((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ServiceObject_Default_Function", "NO ACTION"));
    return OK;
}

static STATUS ServiceObject_AbrDelivery(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    STATUS status = OK;
    SI_RESPONSE_Handlers *si_subResponseChain = f_cmdc_ServiceObject_AbrDelivery;

     while((OK == status)&&(*si_subResponseChain != NULL))
     {
        status = (*si_subResponseChain++)(current_service, current_response);
     }
     CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ServiceObject_AbrDelivery", "Status = [%d]",status));
     return status;
}

static STATUS ServiceObject_MulticastDelivery(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    STATUS status = OK;
    SI_RESPONSE_Handlers *si_subResponseChain = f_cmdc_ServiceObject_MulticastDelivery;

    while((OK == status)&&(*si_subResponseChain != NULL))
    {
        status = (*si_subResponseChain++)(current_service, current_response);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ServiceObject_MulticastDelivery", "Status = [%d]",status));
    return status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Get_ServiceDelivery_type
 *  Description   : Retrieves Service Delivery Type
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Get_ServiceDelivery_type(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response)

{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                         CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE,
                                         &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        current_service->service_delivery.del_type = GetDeliveryType(int_prop_data);
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SI_RESPONSE_Get_ServiceDelivery_type",
                    "service_delivery type is %u",
                    current_service->service_delivery.del_type));
    }
    return ret_status;
}

 /******************************************************************************
  *
  *  Function Name : GetDeliveryType
  *  Description   : Converts CMDC delivery type to CAL delivery Type
  *
  *  Returns       : ULONG
  *
  ******************************************************************************/
 static CAL_SERVICE_DELIVERY_TYPE GetDeliveryType(ULONG int_prop_data)
{
    CAL_SERVICE_DELIVERY_TYPE del_type = CAL_SERVICE_DEL_INVALID;

    switch(int_prop_data)
    {
        case CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR:
        {
            del_type = CAL_SERVICE_DEL_ABR;
        }
        break;
        case CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST:
        {
            del_type = CAL_SERVICE_DEL_MULTICAST;
        }
        break;
        default:
        break;
    }
    return del_type;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Multicast_AddrType
 *  Description   : Retrieves Multicast Address Type
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Multicast_AddrType(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE,
                                        &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        current_service->service_delivery.delivery_info.multicast_delivery.multicast_addr_type = GetMulticastAddrType(int_prop_data);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Multicast_AddrType", "Status = [%d]",ret_status));
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : GetMulticastAddrType
 *  Description   : Converts CMDC Multicast Address type to CAL Multicast Address type
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static MULTICAST_ADDR_TYPE GetMulticastAddrType(ULONG int_prop_data)
{
    MULTICAST_ADDR_TYPE addr_type = IPV4ASM;

    switch(int_prop_data)
    {
        case CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4ASM:
        {
            addr_type = IPV4ASM;
        }
        break;

        default:
        break;
    }
    return addr_type;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Multicast_GroupAddress
 *  Description   : Retrieves Group Address
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Multicast_GroupAddress(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elemts = 1;
    SYSTEMSTRING_Handle string_handle = SYSTEMSTRING_NULL_HANDLE;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                    CMDC_API_PROPERTY_SERVICE_DELIVERY_S_GROUP_ADDR,
                                                    0,
                                                    &num_elemts,
                                                    &string_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        ret_status = Cal_SystemStringGetBytes(string_handle,
                                      &current_service->service_delivery.delivery_info.multicast_delivery.group_addr[0],
                                      GROUP_ADDR_LENGTH,
                                      &current_service->service_delivery.delivery_info.multicast_delivery.addr_length);

        Cal_SystemStringDestroy(string_handle);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Multicast_GroupAddress", "Status = [%d]",ret_status));
    return ret_status;
 }

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Multicast_Port
 *  Description   : Retrieves Port field
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Multicast_Port(SERVICE_LIST *current_service,
                                                           CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                    CMDC_API_PROPERTY_SERVICE_DELIVERY_I_PORT,
                                    &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        current_service->service_delivery.delivery_info.multicast_delivery.port = (USHORT)int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "SI_RESPONSE_Multicast_Port",
                      "Multicast Port [%d]",
                      current_service->service_delivery.delivery_info.multicast_delivery.port));
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Multicast_Port", "Status = [%d]",ret_status));
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Abr_ServiceURI
 *  Description   : Retrieves Abr Service URI
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Abr_ServiceURI(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEMSTRING_Handle str_servuri = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_SERVICE_DELIVERY_S_URI,
                                                     0,
                                                     &num_result_elems,
                                                     &str_servuri);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {

        (void)Cal_SystemStringGetBytes(str_servuri,
                                     &current_service->service_delivery.delivery_info.abr_delivery.uri[0],
                                     NW_PB_MAX_URL_LENGTH,
                                     &current_service->service_delivery.delivery_info.abr_delivery.uri_length);

        Cal_SystemStringDestroy(str_servuri);
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SI_RESPONSE_Abr_ServiceURI",
                     "service url %s",
                     current_service->service_delivery.delivery_info.abr_delivery.uri));

    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Abr_ServiceURI", "Status = [%d]",ret_status));
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Abr_AbrMode
 *  Description   : Retrieves Abr mode
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Abr_AbrMode(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG result = 0;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                        CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
                                        &result);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        current_service->service_delivery.delivery_info.abr_delivery.abr_mode = (ABR_MODE)result;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Abr_AbrMode", "Status = [%d]",ret_status));
    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Abr_ServiceRestartType
 *  Description   : Retrieves Abr Service Restart Type
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Abr_ServiceRestartType(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                            CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE,
                                            &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {
        current_service->service_delivery.delivery_info.abr_delivery.restart_type = RetrievRestartTvType(int_prop_data);
    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Abr_ServiceRestartWindow
 *  Description   : Retrieves Abr Service Restart Window
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Abr_ServiceRestartWindow(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    STATUS ret_status = NOT_OK;
    ULONG int_prop_data = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                          CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_WINDOW,
                                          &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( (OK == ret_status) &&
        (CAL_RESTART_TYPE_WINDOW == current_service->service_delivery.delivery_info.abr_delivery.restart_type))
    {
        current_service->service_delivery.delivery_info.abr_delivery.restart_window = (int_prop_data * 60);/* In seconds */
    }
    return OK;
}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceRef
 *  Description   : Retrieves Service Ref
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceRef(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    SYSTEMLOCATOR_Handle loc_servref = SYSTEMLOCATOR_NULL_HANDLE;
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyLocator(current_response->object_handle,
                                                      CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL,
                                                      0,
                                                      &num_result_elems,
                                                      &loc_servref);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if( OK == ret_status)
    {

        /* Get the Service Reference */
        (void)Cal_SystemLocatorGetDvbTriplet(loc_servref,
                                            &current_service->service_ref);

        Cal_SystemLocatorDelete(loc_servref);
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "SI_RESPONSE_ServiceRef",
                   "service_ref 0x%x 0x%x 0x%x",
                   current_service->service_ref.service_id,
                   current_service->service_ref.transport_stream_id,
                   current_service->service_ref.original_network_id));
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_ServiceRef", "Status = [%d]",ret_status));
    return ret_status;
 }

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceGenre
 *  Description   : Retrieves Service Genre
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceGenre(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT sub_object = {0};
    uint32_t  numElmts = 1, indx = 0, elements = 1;

    cmdc_api_status = CMDC_API_Get_PropertyCount(current_response->object_handle,
                                                  CMDC_API_PROPERTY_SERVICE_OBJECT_GENRE,
                                                  &numElmts);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);
    if (OK == ret_status)
    {

        numElmts = MIN(numElmts, MAX_NUM_OF_SERVICE_GENRES_SUPPORTED);

        current_service->service_genre.num_of_genres = numElmts;

        for (indx = 0; indx < numElmts; indx++)
        {
            CMDC_API_Get_PropertyObject(current_response->object_handle,
                                           CMDC_API_PROPERTY_SERVICE_OBJECT_GENRE,
                                           indx,
                                           &elements,
                                           &sub_object.object_handle);

            SI_RESPONSE_Genre_Handler(current_service, &sub_object, indx);

            elements = 1;
        }
    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Genre_Handler
 *  Description   : Calls Genre Handler
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static void SI_RESPONSE_Genre_Handler(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                  uint32_t indx)
{
    SI_RESPONSE_Genre *genre_handler =  f_cmdc_service_genre;

    while (NULL != *genre_handler)
    {
        (*genre_handler++)(current_service, current_response, indx);
    }
}

/******************************************************************************
 *
 *  Function Name : SI_Response_ServiceGenre_id
 *  Description   : Retrieves Genre ID
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static void SI_Response_ServiceGenre_id(SERVICE_LIST *current_service,
                                                 CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                  uint32_t indx)
{
    ULONG value = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = Get_PropertyInt(current_response->object_handle,
                                        CMDC_API_PROPERTY_SERVICE_GENRE_I_ID,
                                        &value);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        current_service->service_genre.service_genre_bytes[indx] = (UBYTE)value;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_Response_ServiceGenre_id",
                   "Genre [%x] for index %d",current_service->service_genre.service_genre_bytes[indx], indx));
    }
}

/******************************************************************************
 *
 *  Function Name : Process_ServiceList_Response
 *  Description   : Retrieves Service list  count and triggers further processing
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS SI_RESPONSE_Process_ServiceList(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                       CAL_SESSION *cal_session)
{
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Get_PropertyCount( current_response->response_handle,
                                                CMDC_API_PROPERTY_SERVICE_OBJECT ,
                                                &num_result_elems);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if((ret_status == OK) && (num_result_elems > 0) )
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "SI_RESPONSE_Process_ServiceList",
                    "Number of services is %d",num_result_elems));

        ProcessServiceList(current_response, num_result_elems, cal_session);
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : ProcessServiceList
 *  Description   : Retrieves Service list  for all the services and stores
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
/*ULive01466857*/
static void ProcessServiceList(CAL_CMDC_RESPONSE_OBJECT * current_response,
                               uint32_t num_result_elems,
                               CAL_SESSION *cal_session)
{
    CalUpdateSIDataBase(current_response, num_result_elems, cal_session);

    if(IsServiceListAcquired(current_response, cal_session) != TRUE)
    {
        ProceedNextServiceListRequest(current_response, cal_session);
    }
    else
    {
        /*Once we are completely done with service list acquisition then update the actual and Update Pointers */
        /*ULive01722071*/
        UpdateServiceListData();

        NotifyServiceList(cal_session);

        /* Request cmdc for region information */
        Cal_RegionInfoRequest();
    }
}

/******************************************************************************
 *
 *  Function Name : CalUpdateNWFDataBase
 *  Description   : Retrieve the service list and Updates the network file database
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
static void CalUpdateSIDataBase(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                 uint32_t num_result_elems,
                                 CAL_SESSION *cal_session)
{
    USHORT present_serv_index = 0;

    present_serv_index = RetrieveServiceList(current_response, num_result_elems, cal_session);
    /*Returns the index where the next entry has to be stored*/

    /*Sets the present index from where we have to start filling the next service object*/
    SetPresentServIndex(present_serv_index, cal_session);
}

/******************************************************************************
 *
 *  Function Name : ProceedNextServiceListRequest
 *  Description   : Sends the subsequent service list request
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
static void  ProceedNextServiceListRequest(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                           CAL_SESSION *cal_session)
{
    /* current_response contains the object handle of the last object in the service list
    Use this to retrieve the service locator which will be used in the next request */

    GetServiceLocator(current_response, cal_session);

    RepeatServiceListRequest(current_response, cal_session);
}

/******************************************************************************
 *
 *  Function Name : GetServiceLocator
 *  Description   : Gets the Service Locator of the last Service List Object
 *                  which will be used in the next service list request.
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
static void GetServiceLocator(CAL_CMDC_RESPONSE_OBJECT * current_response, CAL_SESSION *cal_session)
{
    /*Cleans up the service Locator stored previously in the str locator of cal session*/
    DestroyServiceLocator(cal_session);

    /*Updates str locator of the cal_session with Service Locator of last service object*/
    UpdateServiceLocator(current_response, cal_session);
}

/******************************************************************************
 *
 *  Function Name : DestroyServiceLocator
 *  Description   : Destroys the service locator
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
void DestroyServiceLocator(CAL_SESSION *cal_session)
{
    SYSTEMSTRING_Handle sys_string_handle = NULL;

    if(NULL != cal_session)
    {
        sys_string_handle = cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.str_locator;

        if(NULL != sys_string_handle)
        {
            Cal_SystemStringDestroy(sys_string_handle);
            cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.str_locator = NULL;
        }
    }
}

/******************************************************************************
 *
 *  Function Name : NotifyServiceList
 *  Description   : Notifies the service list Acquistion to Engine
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
static void NotifyServiceList(CAL_SESSION *cal_session)
{
     /* Update the global variable */
    bServiceListAcquiredOnBootup = TRUE;

    SetPresentServIndex(0, cal_session);

    /*Destroy the SystemString Locator */
    DestroyServiceLocator(cal_session);

    /*Notifies Modules service list acquisition status */
    NotifyServiceListAcquisition();
}
static void ClearServiceListSlotOnFailure(SERVICE_LIST *current_service)
{
    memset(current_service,0,sizeof(SERVICE_LIST));
    CAL_MSG_L2((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ClearServiceListSlotOnFailure ","Called !!!"));

}
/******************************************************************************
*
*  Function Name : RetrieveServiceList
*  Description   : Retrieves Service list properties for all the services
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static USHORT RetrieveServiceList(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                  uint32_t num_service_objs,
                                  CAL_SESSION *cal_session)
{
    USHORT i = 0;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_result_elems = 1;
    STATUS ret_status = OK;
    USHORT serv_index = 0;

    serv_index = GetPresentServIndex(cal_session);
    /*ULive01466857*/

    for( i=0 ; (i< num_service_objs) && (serv_index < CAL_MAX_NUMBER_OF_SERVICES); i++ )
    {
        /* Get the Object handle for each service */
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "RetrieveServiceList",
                      "Service index %d",i));

        cmdc_api_status = CMDC_API_Get_PropertyObject(current_response->response_handle,
                                                      CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                      i,
                                                      &num_result_elems,
                                                      &current_response->object_handle);

        GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

        if(ret_status == OK)
        {
            if(cal_session->cal_info_request.req_type == IP_SERVICE_LIST_REQ)
            {
                ret_status = ServiceListTraverse(current_response, serv_index);
            }
            else if(cal_session->cal_info_request.req_type == SAT_SERVICE_LIST_REQ)
            {
                ret_status = SATServiceListTraverse(current_response, serv_index);
            }

            /*ULive01745534*/
            if (ret_status == OK)
            {
                serv_index++;
                num_result_elems = 1;

                IncreamentNumOfServiceByOne();
            }
            else
            {
                IncreamentNumOfInvalidServicesByOne();

                CAL_MSG_L2((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ServiceListTraverse ","Failed !!!"));
                ClearServiceListSlotOnFailure(GetServListByRefUpdateArray(serv_index));
            }
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrieveServiceList ",
                        "Valid Services = [%d] Invalid services = [%d]",GetServListCountUpdateArray(),GetNumberOfInvalidServices()));
        }
    }

    return serv_index;
}

/******************************************************************************
*
*  Function Name : ServiceListTraverse
*  Description   : Traverse visitor chanin for every service
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS ServiceListTraverse(CAL_CMDC_RESPONSE_OBJECT * current_response, USHORT serv_index)
{
    STATUS status = OK;
    SI_RESPONSE_Handlers* siResponseChain = f_cmdc_si_response;

    /*Populate service list for every service */
    /*ULive01722071*/
    while((OK == status)&&(*siResponseChain != NULL))
    {
        status = (*siResponseChain++)(GetServListByRefUpdateArray(serv_index),current_response);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ServiceListTraverse", "Status = [%d]",status));
    return status;
}

/******************************************************************************
*
*  Function Name : SATServiceListTraverse
*  Description   : Traverse visitor chanin for every service
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS SATServiceListTraverse(CAL_CMDC_RESPONSE_OBJECT * current_response, USHORT serv_index)
{
    STATUS status = OK;
    SI_RESPONSE_Handlers* siResponseChain = f_cmdc_sat_si_response;

    /*Populate service list for every service */
    /*ULive01722071*/
    while((OK == status)&&(*siResponseChain != NULL))
    {
        status = (*siResponseChain++)(GetServListByRefUpdateArray(serv_index),current_response);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SATServiceListTraverse", "Status = [%d]",status));
    return status;
}

/******************************************************************************
*
*  Function Name : NotifyServiceListAcquisition
*  Description   : Notifies various Components service list acquisition
*
*  Returns       : None
*
******************************************************************************/
static void NotifyServiceListAcquisition(void)
{
#ifdef FEATURE_DEBUG_DIAGNOSTICS
    SYSTEMTIME_TIMEDATE system_time = 0;
    SYSTEMTIME_CLOCK_CALENDAR clock_calendar = {0};
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
    static int notify_lock_to_app = 0;

    if(0 == notify_lock_to_app)
    {
        /*tell application that we have locked and about to get the service list*/
        (void)XCNotifyNullConsumerStatus();
        notify_lock_to_app = 1;
    }

    /* Set timer for servicelist update */
    Cal_SetServiceListUpdateTimer(CAL_SERVICELIST_UPDATE_TIME);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
    if (SYSTEMTIME_STATUS_OK == SYSTEMTIME_GetLocalTime(&system_time))
    {
        if (SYSTEMTIME_STATUS_OK == SYSTEMTIME_ConvertTimeDateToClockCalendar(system_time, &clock_calendar))
        {
            SetLastServiceListCacheTime(&clock_calendar);
        }
    }
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

    /*Notify App about service list acquisition*/
    NotifyAppServiceListAcquired();

    /*ULive01124563 :- Reminder overlap OSD does not show the IP event when booked w/o RF feed*/
    NotifyRecordPermitted();

    Cal_ServiceListAcquired();
}


/******************************************************************************
*
*  Function Name : NotifyAppServiceListAcquired
*  Description   : Notifies Service lsit acquisition status to App
*
*  Returns       : none
*
******************************************************************************/
static void NotifyAppServiceListAcquired(void)
{
    PL_SERVICE_LIST_ACQUIRED serv_list_acq_payload = {0};
    USHORT bouquet_id = 0;

   (void)GetBouquetIdBySourceType(IP_FRONTEND,&bouquet_id);

    /* Post an event to DBMAN */
	/*ULive01119273-[VIASAT OTT] [Port to main]New event posting required after acquiring NIT */

    serv_list_acq_payload.bouquet_id = bouquet_id;
    serv_list_acq_payload.frontend_delivery_tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
    serv_list_acq_payload.ip_delivery_stream_type = IP_STREAM_TYPE_CMDC_DATA;
    serv_list_acq_payload.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_ACQUIRED;

    (void)OSQEasyPostDlyLoop(&serv_list_acq_payload,
                      sizeof(PL_SERVICE_LIST_ACQUIRED),
                      GetDestinationAppQueue(),
                         OSGetTaskID(),
                      DESTINATION_TASK,
                      EV_SERVICE_LIST_ACQUISITION_STATUS,
                      CAL_API_WAIT_TICKS,
                      CAL_API_TRY_TIMES);
}

/******************************************************************************
*
*  Function Name : GetPresentServIndex
*  Description   : Gets Present Acquired Service Index
*
*  Returns       : index USHORT
*
******************************************************************************/
/*ULive01466857*/
USHORT GetPresentServIndex(CAL_SESSION *cal_session)
{
    return cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.last_acq_serv_index;
}

/******************************************************************************
*
*  Function Name : SetPresentServIndex
*  Description   : Sets Present Acquired Service Index
*
*  Returns       : void
*
******************************************************************************/
/*ULive01466857*/
void SetPresentServIndex(USHORT indx, CAL_SESSION *cal_session)
{
    cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.last_acq_serv_index = indx;
}

/******************************************************************************
*
*  Function Name : IsServiceListAcquired
*  Description   : Check if service list is acquired or another service list
*                  request needs to be sent
*
*  Returns       : BOOLEAN
*
******************************************************************************/
/*ULive01466857*/
static BOOLEAN IsServiceListAcquired(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                     CAL_SESSION *cal_session)
{
    BOOLEAN serv_list_acquired = TRUE;
    USHORT acquired_num_services = 0 ;
    USHORT num_services = 0 ;

    acquired_num_services = GetServListCountUpdateArray();
    acquired_num_services += GetNumberOfInvalidServices(); /*ULive01745534*/

    if(acquired_num_services < current_response->total)
    {
        num_services = (CAL_MAX_NUMBER_OF_SERVICES - acquired_num_services);

        if(num_services > 0)
        {
            cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.num_services_request = MIN(num_services,MAX_CMDC_NUM_SERVICES_SUPPORTED);
            serv_list_acquired = FALSE ;
        }
        else
        {
            cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.num_services_request = 0;
        }
    }

    return serv_list_acquired;
}

/******************************************************************************
 *
 *  Function Name : SI_Response_RetrieveLocator
 *  Description   : Retrieves the Service Locator of the last service list object
 *                  retrieved
 *
 *  Returns       : void
 *
 ******************************************************************************/
 /*ULive01466857*/
static void UpdateServiceLocator(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                 CAL_SESSION *cal_session)
{
    uint32_t num_result_elems = 1;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status= CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle locator_handle = SYSTEMSTRING_NULL_HANDLE;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_SERVICE_S_LOCATOR,
                                                     0,
                                                     &num_result_elems,
                                                     &locator_handle);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if(OK == ret_status)
    {
        cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.str_locator = locator_handle;
    }
}


