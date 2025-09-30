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
*  Author           : Rohit Ballurgi
*  Originated       : 28/6/2011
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apievent.h"
#include "apidbm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "coredbg.h"
#include "database.h"
#include "xconn.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dvb.h"
#include "oob.h"
#include "cal_sienq.h"
#include "nwplbsi.h"

#include "dp_common.h"

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_util.h"

/* EMD Includes */
#include "dp_api.h"
#include "db_init.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "event_log.h"
#include "db_client_api.h"
#include "event_internal.h"


/*lint +e19 +e10*/

#ifdef IP_CMDC_SI_CLIENT
extern BOOLEAN bServiceListAcquiredOnBootup;

extern OS_EVENT* GetDestinationAppQueue(void);

/******************************************************************************
 *
 *  Function Name : GetServListCountUpdateArray
 *  Description   : Gets the number of services in Update Array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : USHORT
 *
 ******************************************************************************/
  /*ULive01722071*/
USHORT GetServListCountUpdateArray(void)
{
    /* TODO: Check and remove this function */
    return 0;
}

/******************************************************************************
 *
 *  Function Name : GetServListByRefActualArray
 *  Description   : Returns the SERVICE LIST Pointer by passing the service index from the actual array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
  /*ULive01722071*/
SERVICE_LIST g_to_be_deleted = {{0}};
SERVICE_LIST *GetServListByRefActualArray(USHORT serv_indx)
{
    /* TODO: Check and remove this function */
    return &g_to_be_deleted;
}

/******************************************************************************
 *
 *  Function Name : GetServListByRefUpdateArray
 *  Description   :  Returns the SERVICE LIST Pointer by passing the service index from the Update array
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
  /*ULive01722071*/
SERVICE_LIST *GetServListByRefUpdateArray(USHORT serv_indx)
{
    /* TODO: Check and remove this function */
    return &g_to_be_deleted;
}

/******************************************************************************
 *
 *  Function Name : CAL_ServiceListRequest
 *  Description   : Passes service list request to CAL
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
void CAL_ServiceListRequest(CAL_REQ_TYPE cal_request_type)
{
    CAL_INFO_REQ cal_info_req;
    STATUS ret_status = OK;

    ClearCalInfoReq(&cal_info_req);

    cal_info_req.synch = FALSE;

    /* Set CAL request type */
    cal_info_req.req_type = cal_request_type;

    /* Register callback to be called from CMDC */
    cal_info_req.callback = CAL_CmdcServiceListResponseCb;

    /*ULive01466857*/
    cal_info_req.info_req.cmdc_req.get_service_list_req.last_acq_serv_index = 0;
    cal_info_req.info_req.cmdc_req.get_service_list_req.num_services_request = (USHORT)MIN(MAX_CMDC_NUM_SERVICES_SUPPORTED,CAL_MAX_NUMBER_OF_SERVICES); /* when configured < max_cmdc_supported */
    cal_info_req.info_req.cmdc_req.get_service_list_req.str_locator = NULL;

    /* Send service list request to CMDC */
    if(OK != CmdcServiceListRequest(&cal_info_req))
    {
        ret_status = NOT_OK;

        CAL_MSG((CORE_SEVERITY_CRITICAL,
                  INS_FILE_LINE,
                  "CAL_ServiceListRequest",
                  "CmdcInfoRequest failed"));
    }
}

/******************************************************************************
 *
 *  Function Name : Cal_ResetServiceList
 *  Description   : When servicelist update is received, service list structure
 *                  has to be reset
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
  /*ULive01722071*/
void Cal_ResetServiceList(void)
{
    /* TODO: Needs to remove all services */
}

/****************************************************************************
*
*  Function Name:  GetServiceRefbyIndex
*  Description   :Returns the serviceRef based on Index passed
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
/*ULive01722071*/
void GetServiceRefbyIndex(USHORT serv_index,SERVICE_REF *service_ref)
{
     SERVICE_LIST *actual_array_pointer = NULL;

     actual_array_pointer = GetServListByRefActualArray(serv_index);

     if (NULL != actual_array_pointer)
     {
         *service_ref = actual_array_pointer->service_ref;
     }
}

/****************************************************************************
*
*  Function Name:  CheckServiceNameLimit
*  Description   :your description about this function here
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
/*ULive01722071*/
UBYTE CheckServiceNameLimit(USHORT serv_indx, UBYTE max_size)
{
    UBYTE length_limit = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        length_limit = CheckLengthLimit((UBYTE)actual_array_pointer->service_name_len, max_size);
    }

    return length_limit;
}

/****************************************************************************
*
*  Function Name:  CheckServiceProviderLimit
*  Description   :Checks the service provider name length with the max size
*  Parameters    : USHORT serv_indx, UBYTE max_size
*  Returns       : UBYTE
*
*****************************************************************************/
/*ULive01722071*/
UBYTE CheckServiceProviderLimit(USHORT serv_indx, UBYTE max_size)
{
    SERVICE_LIST *actual_array_pointer = NULL;
    UBYTE length_limit = 0;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        length_limit = CheckLengthLimit((UBYTE)actual_array_pointer->service_provider_name_length, max_size);
    }

    return length_limit;
}

/****************************************************************************
*
*  Function Name:  CheckLengthLimit
*  Description   :Checks the length with the max value
*  Parameters    : UBYTE length, UBYTE max_size
*  Returns       : UBYTE
*
*****************************************************************************/
UBYTE CheckLengthLimit(UBYTE length, UBYTE max_size)
{
    if(length > max_size)
    {
        length = (max_size - 1);
    }

    return length;
}

/****************************************************************************
*
*  Function Name:  GetServiceName
*  Description   :Returns the service name
*  Parameters    : UBYTE *name, USHORT serv_indx, UBYTE name_length
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void GetServiceName(UBYTE *name, USHORT serv_indx, UBYTE name_length)
{
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        (void)memcpy((void*)name, (void*)actual_array_pointer->service_name, name_length);
        name[name_length] = '\0';
    }
}

/****************************************************************************
*
*  Function Name:  GetServiceProviderName
*  Description   :Returns the Service Provider Name
*  Parameters    : UBYTE *provider, USHORT serv_indx, UBYTE provider_length
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void GetServiceProviderName(UBYTE *provider, USHORT serv_indx, UBYTE provider_length)
{
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        (void)memcpy((void*)provider, (void*)actual_array_pointer->service_provider, provider_length);
        provider[provider_length] = '\0';
    }
}

/****************************************************************************
*
*  Function Name:  PopulateServiceInfo
*  Description   :Populates params in service info
*  Parameters    : SERV_INFO *service_info, USHORT serv_indx
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void PopulateServiceInfo(SERV_INFO *service_info, USHORT serv_indx)
{
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        service_info->eitpf_flag = actual_array_pointer->service_info.eitpf_flag;
        service_info->eitsc_flag = actual_array_pointer->service_info.eitsc_flag;
        service_info->free_ca_mode = actual_array_pointer->service_info.free_ca_mode;
        service_info->running_status = actual_array_pointer->service_info.running_status;
    }
}

/****************************************************************************
*
*  Function Name:  ServiceTypeByIndex
*  Description   :Returns service Type by Index
*  Parameters    : ULONG serv_indx
*  Returns       : UBYTE
*
*****************************************************************************/
/*ULive01722071*/
UBYTE ServiceTypeByIndex(ULONG serv_indx)
{
    SERVICE_LIST *actual_array_pointer = NULL;
    UBYTE service_type = 0;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        service_type = actual_array_pointer->service_type;
    }

    return service_type;
}

/****************************************************************************
*
*  Function Name:  PopulateServiceRef
*  Description   :Populates service Reference
*  Parameters    : SERVICE_REF *service_ref, USHORT serv_indx
*  Returns       : STATUS
*
*****************************************************************************/
/*ULive01722071*/
STATUS PopulateServiceRef(SERVICE_REF *service_ref, USHORT serv_indx)
{
    STATUS ret_status = NOT_OK;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        (void)memcpy(service_ref, &actual_array_pointer->service_ref, sizeof(SERVICE_REF));

        CAL_MSG((CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "PopulateServiceRef",
            "service_ref 0x%x 0x%x 0x%x",
            service_ref->service_id,
            service_ref->transport_stream_id,
            service_ref->original_network_id));

         ret_status  = OK;
    }

    return ret_status;

}

/****************************************************************************
*
*  Function Name:  ProcessServiceReference
*  Description   : Proces Service Ref
*  Parameters    : UBYTE service_type, SERVICE_REF *service_ref, USHORT serv_indx
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
/*ULive01722071*/
STATUS ProcessServiceReference(UBYTE service_type, SERVICE_REF *service_ref, USHORT serv_indx )
{
    STATUS ret_status = NOT_OK;
    SERVICE_LIST *actual_array_pointer = NULL;

    if(service_type == ST_ALL_TYPES)/* Any service type */
    {
        ret_status = PopulateServiceRef(service_ref, serv_indx);
    }
    else  if (NULL != (actual_array_pointer = GetServListByRefActualArray(serv_indx)))
    {
        if(service_type == actual_array_pointer->service_type)
        {
            ret_status = PopulateServiceRef(service_ref, serv_indx);
        }
    }

    return ret_status;
}



/****************************************************************************
*
*  Function Name:  GetServiceTypeByIndex
*  Description   :Returns Service Type
*  Parameters    : USHORT
*  Returns       : UBYTE
*
*****************************************************************************/
/*ULive01722071*/
UBYTE GetServiceTypeByIndex(USHORT serv_indx)
{
    UBYTE service_type = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        service_type = (UBYTE)actual_array_pointer->service_type;
    }

    return service_type;
}

/****************************************************************************
*
*  Function Name:  GetPseudoChannelNumber
*  Description   :yReturns pseudo Channel Number
*  Parameters    : USHORT
*  Returns       : USHORT
*
*****************************************************************************/
/*ULive01722071*/
USHORT GetPseudoChannelNumber(USHORT serv_indx)
{
    USHORT chan_num = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(serv_indx);

    if (NULL != actual_array_pointer)
    {
        chan_num = (USHORT)actual_array_pointer->pseudo_chan_no;
    }

    return chan_num;
}

/****************************************************************************
*
*  Function Name:  GetCMDCServiceId
*  Description   :Returns CMDC service ID
*  Parameters    : USHORT
*  Returns       : ULONG
*
*****************************************************************************/
/*ULive01722071*/
MEMORY_OBJECT* GetCMDCServiceId(USHORT service_indx)
{
    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    MEMORY_OBJECT *serv_id_memobj = NULL;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(service_indx);

    if (NULL != actual_array_pointer)
    {
        serv_id_memobj = &actual_array_pointer->cmdc_service_id;
    }

    return serv_id_memobj;
}

/****************************************************************************
*
*  Function Name:  GetRestartType
*  Description   :Retuns Restart Type
*  Parameters    : USHORT
*  Returns       : CAL_RESTART_TV_TYPE
*
*****************************************************************************/
/*ULive01722071*/
CAL_RESTART_TV_TYPE GetRestartType(USHORT indx)
{
    CAL_RESTART_TV_TYPE restart_tv_type = CAL_RESTART_TYPE_UNDEF;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(indx);

    if (NULL != actual_array_pointer)
    {
        restart_tv_type = actual_array_pointer->service_delivery.delivery_info.abr_delivery.restart_type;
    }

    return restart_tv_type;
}

/****************************************************************************
*
*  Function Name:  GetRestartWindow
*  Description   :Returns Restart Window
*  Parameters    : USHORT
*  Returns       : ULONG
*
*****************************************************************************/
/*ULive01722071*/
ULONG GetRestartWindow(USHORT indx)
{
    ULONG restart_window = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(indx);

    if (NULL != actual_array_pointer)
    {
        restart_window = actual_array_pointer->service_delivery.delivery_info.abr_delivery.restart_window;
    }

    return restart_window;
}

/****************************************************************************
*
*  Function Name:  GetRestartURI
*  Description   :Returns Restart URI
*  Parameters    : UBYTE *url, USHORT indx
*  Returns       : void
*
*****************************************************************************/
/*ULive01722071*/
void GetRestartURI(UBYTE *url, USHORT indx)
{
    SERVICE_LIST *actual_array_pointer = NULL;

    actual_array_pointer = GetServListByRefActualArray(indx);

    if (NULL != actual_array_pointer)
    {
        (void)memcpy((void*)url,
            (void*)actual_array_pointer->service_delivery.delivery_info.abr_delivery.uri,
            actual_array_pointer->service_delivery.delivery_info.abr_delivery.uri_length);
    }
}

/****************************************************************************
*
*  Function Name:  GetServiceListByRef
*  Description   :Gets Service List by service Ref Index
*  Parameters    : USHORT
*  Returns       : SERVICE_LIST *
*
*****************************************************************************/
/*ULive01722071*/
SERVICE_LIST* GetServiceListByRef(USHORT service_indx)
{
    return  GetServListByRefActualArray(service_indx);
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/******************************************************************************
 *
 *  Function Name : SetLastServiceListCacheTime
 *  Description   : Sets the last time when the service list was cached.
 *
 *  Params        : SYSTEMTIME_CLOCK_CALENDAR *cache_time
 *
 *  Returns       : none
 *
 ******************************************************************************/
void SetLastServiceListCacheTime(SYSTEMTIME_CLOCK_CALENDAR *cache_time)
{
    if (cache_time != NULL)
    {
        actual_pointer->clock_calendar = *cache_time;
    }
}

/******************************************************************************
 *
 *  Function Name : GetLastServiceListCacheTime
 *  Description   : Sets the last time when the service list was cached.
 *
 *  Params        : UBYTE *diagnostics_info, USHORT buffer_size
 *
 *  Returns       : none
 *
 ******************************************************************************/
void GetLastServiceListCacheTime(UBYTE *diagnostics_info, USHORT buffer_size)
{
    UBYTE err = OS_TIMEOUT;

    if ((diagnostics_info != NULL) && (buffer_size != 0))
    {
        SERVICE_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            snprintf((char *)diagnostics_info, buffer_size, "Last Service List Cache time = %u:%u:%u\r\n",
                actual_pointer->clock_calendar.hour, actual_pointer->clock_calendar.minute,
                actual_pointer->clock_calendar.second);

            snprintf((char *)(diagnostics_info + strlen((char *)diagnostics_info)), (buffer_size - strlen((char *)diagnostics_info)), "Last Service List Cache date = %u-%u-%u\r\n",
                actual_pointer->clock_calendar.day, actual_pointer->clock_calendar.month, actual_pointer->clock_calendar.year);

            SERVICE_LIST_SEM_POST();
        }
    }
}
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef CAL_EIT_TEST_CODE
extern void cal_test_schedule_eit();
/******************************************************************************
 *
 *  Function Name : Cal_TestEitFlow
 *******************************************************************************/
/*ULive01722071*/
void Cal_TestEitFlow(void)
{
    UBYTE indx = 0;
    SERVICE_LIST *actual_array_pointer = NULL;

    Cal_CommenceScheduleOrder();

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "Cal_TestEitFlow",
                "no of services %u",
                GetServListCountActualArray()));

    for(indx = 0; indx < GetServListCountActualArray(); indx++)
    {
       actual_array_pointer = GetServListByRefActualArray(indx);

       Cal_EnableEitService(&actual_array_pointer->service_ref);
    }

    cal_test_schedule_eit();
}
#endif /* CAL_EIT_TEST_CODE */


/******************************************************************************
 *
 *  Function Name : ServicelistTimedout
 *  Description   : Called on service list timeout, passes timeout event to app
 *
 *  Params        : [IN] USHORT bouquet_id
 *  Changes       : none
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
STATUS ServicelistTimedout(USHORT bouquet_id)
{
    STATUS ret_status = NOT_OK;
    DBS_PL_APP_SVC_LIST_STATUS  svc_list_status = {0};
    SYSTEM_STATUS               system_status = DP_API_STATUS_NOT_OK;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "ServicelistTimedout",
             "Service list: NIT and BAT timed out bouquet_id %u",
             bouquet_id));

    /*ULive01119273-[VIASAT OTT] [Port to main]New event posting required after acquiring NIT */
/*    serv_list_acq_payload.bouquet_id = bouquet_id;
    serv_list_acq_payload.frontend_delivery_tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
    serv_list_acq_payload.ip_delivery_stream_type = IP_STREAM_TYPE_CMDC_DATA;
    serv_list_acq_payload.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_TIMEOUT;

    ret_status = OSQEasyPostDlyLoop(&serv_list_acq_payload,
                                    sizeof(PL_SERVICE_LIST_ACQUIRED),
                                    GetDestinationAppQueue(),
                                    GetCalTaskSourceId(),
                                    DESTINATION_TASK,
                                    EV_SERVICE_LIST_ACQUISITION_STATUS,
                                    5,
                                    3);
*/

        svc_list_status.bouquet_id = bouquet_id;
        svc_list_status.list_size = 0;
        svc_list_status.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_TIMEOUT;
        if(!SYSTEM_STATUS_IS_OK(system_status = DBC_NotifyClient(
                                                    DP_API_INVALID_HANDLE,
                                                    EVENT_DBS_SVC_LIST_STATUS,
                                                    (void *)&svc_list_status)))
        {
        }
    return ret_status;
}

#endif /* IP_CMDC_SI_CLIENT */

