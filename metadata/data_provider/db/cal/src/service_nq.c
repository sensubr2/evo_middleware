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
#include "apidbm.h"
#include "apisvm.h"
#include "apievent.h"
#include "apirtc.h"

#include "locator.h"
#include "service_common.h"

/* Intermodule includes */
#include "dp_common.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "coredbg.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "nwplbsi.h"

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_util.h"

#include "dp_api.h"
#include "service_cfg.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "service_db.h"

/*lint +e19 +e10*/

#ifdef ENABLE_EMD_SUPPORT
extern STATUS DBUTIL_GetCMDCService_DeliveryParams(_in_ SERVICE_REF *service_ref,
                                _out_ IP_DELIVERY_DESC_EX *ip_delivery_params);
#endif

#if 0

/* Function Declarations */
static STATUS GetRestartServiceProperty(const SERVICE_REF* service_ref,
                                        RESTART_SERVICE_PROPERTY* restart_property);
static STATUS GetRestartServiceUrl(const SERVICE_REF* service_ref, UBYTE *url);


STATUS Cal_GetRestartCatchupCapabilities(RESTART_CATCHUP_PROPERTY req_type, void* req_obj, void* resp_obj);
static void GetPseudoChannelDetails(USHORT logical_number, PSEUDO_STORAGE *pseudo_store);

static BOOLEAN CompareCmdcServiceId(const void *serv_id1, const void *serv_id2);

/* Function Definitions */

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
STATUS Cal_GetEpgInformation(const SERVICE_REF *service_ref, EPG_INFO_FROM_SDT *epg_information)
{
    STATUS ret_status = NOT_OK;
    USHORT serv_indx = 0;
    SERVICE_REF ref_service = {0};
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
        {
            GetServiceRefbyIndex( serv_indx, &ref_service);

            if(OK == CompareServiceRef(service_ref, &ref_service))
            {
                epg_information->num_of_genres = GetNumGenresByIndex(serv_indx);

                RetrieveGenreByteByIndex(epg_information, serv_indx);

                epg_information->service_genre_bytes[epg_information->num_of_genres] = '\0';

                ret_status = OK;
                break;
            }
        }

        SERVICE_LIST_SEM_POST();
    }

    CAL_MSG((CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "Cal_GetEpgInformation",
            "ret_status is %u, service_ref 0x%x 0x%x 0x%x",
            ret_status,
            service_ref->service_id,
            service_ref->transport_stream_id,
            service_ref->original_network_id));

    return ret_status;
}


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
STATUS Cal_GetServiceName(const SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size)
{
    STATUS ret_status = NOT_OK;
    USHORT serv_indx = 0;
    UBYTE name_length = 0;
    SERVICE_REF ref_service = {0};
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if ( OS_NO_ERR == err)
    {
        for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
        {
            GetServiceRefbyIndex( serv_indx, &ref_service);

            if(OK == CompareServiceRef(service_ref, &ref_service))
            {
                name_length = CheckServiceNameLimit(serv_indx, max_size);

                GetServiceName(name, serv_indx, name_length);

                CAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "Cal_GetServiceName",
                        "service name %s ",
                        name));

                ret_status = OK;
                break;
            }
        }

        SERVICE_LIST_SEM_POST();
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_GetServiceName",
                 "Failed: service_ref 0x%x 0x%x 0x%x ",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id));
    }

    return ret_status;
}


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
STATUS Cal_GetServiceProvider(const SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size)
{
    STATUS ret_status = NOT_OK;
    USHORT serv_indx = 0;
    UBYTE provider_length = 0;
    SERVICE_REF ref_service = {0};
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
        {
            GetServiceRefbyIndex( serv_indx, &ref_service);

            if(OK == CompareServiceRef(service_ref, &ref_service))
            {
                provider_length = CheckServiceProviderLimit(serv_indx, max_size);

                GetServiceProviderName(provider, serv_indx, provider_length);

                CAL_MSG_L2((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "Cal_GetServiceProvider",
                        "provider %s ",
                        provider));

                ret_status = OK;
                break;
            }
        }

        SERVICE_LIST_SEM_POST();
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_GetServiceProvider",
                 "Failed: service_ref 0x%x 0x%x 0x%x",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id));
    }

    return ret_status;
}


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
STATUS Cal_GetServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    STATUS ret_status = NOT_OK;
    USHORT serv_indx = 0;
    SERVICE_REF ref_service = {0};
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
        {
            GetServiceRefbyIndex( serv_indx, &ref_service);

            if(OK == CompareServiceRef(service_ref, &ref_service))
            {
                PopulateServiceInfo(service_info, serv_indx);

                CAL_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "Cal_GetServiceInfo",
                        "service_ref 0x%x 0x%x 0x%x eitpf_flag %u eitsc_flag %u free_ca_mode %u running_status %u",
                        service_ref->service_id,
                        service_ref->transport_stream_id,
                        service_ref->original_network_id,
                        service_info->eitpf_flag,
                        service_info->eitsc_flag,
                        service_info->free_ca_mode,
                        service_info->running_status));

                ret_status = OK;
                break;
            }
        }

        SERVICE_LIST_SEM_POST();
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_GetServiceInfo",
                 "Not found service_ref 0x%x 0x%x 0x%x",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id));
    }

    return ret_status;
}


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
USHORT Cal_GetNumServices(UBYTE service_type)
{
    USHORT service_count = 0;
    USHORT serv_indx = 0;
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        if(ST_ALL_TYPES == service_type)
        {
            service_count = GetServListCountActualArray();
        }
        else
        {
            for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
            {
                if(service_type == ServiceTypeByIndex(serv_indx))
                {
                    service_count++;
                }
            }
        }

        SERVICE_LIST_SEM_POST();
    }
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_GetNumServices",
             "service_type %u service_count %u",
             service_type, service_count));

    return service_count;
}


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
STATUS Cal_GetServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref)
{
    USHORT serv_indx = 0;
    STATUS ret_status = NOT_OK;
    UBYTE err = OS_TIMEOUT;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_GetServiceRef",
             "service_type %u service_number %u",
             service_type, service_number));

     /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        if(service_number < GetServListCountActualArray())
        {
             serv_indx = service_number;

             ret_status = ProcessServiceReference(service_type, service_ref, serv_indx);
        }

            SERVICE_LIST_SEM_POST();
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_GetServiceRef",
                 "Failed: service_type %u service_number %u",
                 service_type, service_number));
    }

    return ret_status;
}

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
STATUS Cal_GetServiceType(const SERVICE_REF *service_ref, UBYTE *service_type)
{
    USHORT serv_indx = 0;
    STATUS ret_status = NOT_OK;
    SERVICE_REF ref_service = {0};
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
        {
            GetServiceRefbyIndex( serv_indx, &ref_service);

            if(OK == CompareServiceRef(service_ref, &ref_service))
            {
                *service_type = GetServiceTypeByIndex(serv_indx);

                CAL_MSG_L2((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "Cal_GetServiceType",
                            "service_ref 0x%x 0%x 0x%x service_type %u",
                            service_ref->service_id,
                            service_ref->transport_stream_id,
                            service_ref->original_network_id,
                            *service_type));

                ret_status = OK;
                break;
            }
        }

        SERVICE_LIST_SEM_POST();
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_GetServiceType",
                 "Failed: service_ref 0x%x 0%x 0x%x",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : Cal_GetPseudoChannel
 *  Description   : Function takes 'this_ch' number as input, it returns first
 *                  pseudo channel number, last pseudo channel number and previous
 *                  and next pseudo channel number to the 'this_ch'
 *
 *  Params        : [IN/OUT] PSEUDO_STORAGE *pseudo_store
 *  Changes       :    none
 *  Returns       : STATUS OK     success
 *                         ERROR  failure
 *
 ******************************************************************************/
STATUS Cal_GetPseudoChannel(PSEUDO_STORAGE *pseudo_store)
{
    STATUS ret_status = ERROR;
    USHORT serv_indx = 0;
    USHORT logical_number;

    pseudo_store->first_ch = LOGICAL_CHANNEL_MAX;
    pseudo_store->prev_ch = LOGICAL_CHANNEL_MIN;
    pseudo_store->next_ch = LOGICAL_CHANNEL_MAX;
    pseudo_store->last_ch = LOGICAL_CHANNEL_MIN;

    for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
    {
        logical_number = GetPseudoChannelNumber(serv_indx);

        GetPseudoChannelDetails(logical_number, pseudo_store);
    }

    ret_status = OK;

    return ret_status;
}

/****************************************************************************
*
*  Function Name:  GetPseudoChannelDetails
*  Description   :Gets pseudo Channel Details
*  Parameters    : USHORT logical_number, PSEUDO_STORAGE *pseudo_store
*  Returns       : void
*
*****************************************************************************/
static void GetPseudoChannelDetails(USHORT logical_number, PSEUDO_STORAGE *pseudo_store)
{
    if(logical_number < pseudo_store->first_ch)
    {
        pseudo_store->first_ch = logical_number;
    }

    if((logical_number < pseudo_store->this_ch) &&
    (logical_number > pseudo_store->prev_ch))
    {
        pseudo_store->prev_ch = logical_number;
    }

    if((logical_number > pseudo_store->this_ch) &&
    (logical_number < pseudo_store->next_ch))
    {
        pseudo_store->next_ch = logical_number;
    }

    if(logical_number > pseudo_store->last_ch)
    {
        pseudo_store->last_ch = logical_number;
    }
}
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
STATUS Cal_GetNextPseudoChNum(USHORT this_ch, USHORT *next_ch)
{
    PSEUDO_STORAGE pseudo_store = {0};
    STATUS ret_status = NOT_OK;
    UBYTE err = OS_TIMEOUT;

    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        pseudo_store.this_ch = this_ch;

        ret_status = Cal_GetPseudoChannel(&pseudo_store);

        if(OK == ret_status)
        {
            if (pseudo_store.this_ch >= pseudo_store.last_ch)
            {
                next_ch[0] = pseudo_store.first_ch;
            }
            else
            {
                next_ch[0] = pseudo_store.next_ch;
            }

            CAL_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "Cal_GetNextPseudoChNum",
                    "this_ch %u next_ch %u",
                    this_ch, next_ch[0]));
        }

        SERVICE_LIST_SEM_POST();
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_GetNextPseudoChNum",
                 "Failed: this_ch %u", this_ch));
    }

    return ret_status;
}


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
STATUS Cal_GetPrevPseudoChNum(USHORT this_ch, USHORT *prev_ch)
{
    PSEUDO_STORAGE pseudo_store = {0};
    STATUS ret_status = NOT_OK;
    UBYTE err = OS_TIMEOUT;

    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        pseudo_store.this_ch = this_ch;

        ret_status = Cal_GetPseudoChannel(&pseudo_store);

        if(OK == ret_status)
        {
            if (pseudo_store.first_ch >= pseudo_store.this_ch)
            {
                prev_ch[0] = pseudo_store.last_ch;
            }
            else
            {
                prev_ch[0] = pseudo_store.prev_ch;
            }

            CAL_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "Cal_GetPrevPseudoChNum",
                    "this_ch %u prev_ch %u ",
                    this_ch, prev_ch[0]));
        }

        SERVICE_LIST_SEM_POST();
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_GetPrevPseudoChNum",
                 "Failed: this_ch %u", this_ch));
    }

    return ret_status;
}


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
STATUS Cal_ServiceRefToPseudoCh(const SERVICE_REF *service_ref, USHORT *ch_no)
{
    USHORT serv_indx = 0;
    STATUS ret_status = NOT_OK;
    SERVICE_REF ref_service = {0};
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if ( OS_NO_ERR == err)
    {
        for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
        {
            GetServiceRefbyIndex( serv_indx, &ref_service);

            if(OK == CompareServiceRef(service_ref, &ref_service))
            {
                ch_no[0] = GetPseudoChannelNumber(serv_indx);

                CAL_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "Cal_ServiceRefToPseudoCh",
                        "ch_no %u", ch_no[0]));

                ret_status = OK;
                break;
                }
        }

        SERVICE_LIST_SEM_POST();
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_ServiceRefToPseudoCh",
                 "Failed: serv_ref 0x%x 0x%x 0x%x",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id));
    }

    return ret_status;
}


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
STATUS Cal_PseudoChToServiceRef(USHORT ch_no, SERVICE_REF *service_ref)
{
    USHORT serv_indx = 0;
    STATUS ret_status = NOT_OK;
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if ( OS_NO_ERR == err)
    {
        for(serv_indx = 0; serv_indx < GetServListCountActualArray(); serv_indx++)
        {
            if(ch_no == GetPseudoChannelNumber(serv_indx))
            {
                (void)PopulateServiceRef(service_ref, serv_indx);

                CAL_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "Cal_PseudoChToServiceRef",
                        "service_ref 0x%x 0x%x 0x%x",
                        service_ref->service_id,
                        service_ref->transport_stream_id,
                        service_ref->original_network_id));

                ret_status = OK;
                break;
            }
        }

        SERVICE_LIST_SEM_POST();
    }
    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "Cal_PseudoChToServiceRef",
                 "Failed: ch_no %u", ch_no));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : MapCmdcServiceIdToServiceRef
 *  Description   : Returns cmdc service reference for the requested service
 *
 *  Params        : [OUT]  ULONG *cmdc_service_id
 *                  [IN] const SERVICE_REF *service_ref
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 * CQ 1490697 - Change interpretation of CMDC service id from Int to string
 ******************************************************************************/
/*Semaphore Protection is done in the caller context*/
STATUS MapCmdcServiceIdToServiceRef(MEMORY_OBJECT *cmdc_service_id, SERVICE_REF *service_ref)
{
    USHORT service_indx = 0;
    STATUS ret_status = NOT_OK;
    MEMORY_OBJECT *p_cmdc_serv_id = NULL;

    for(service_indx = 0; service_indx < GetServListCountActualArray(); service_indx++)
    {
        p_cmdc_serv_id = GetCMDCServiceId(service_indx);

        if(TRUE == (CompareCmdcServiceId(p_cmdc_serv_id->ptr, cmdc_service_id->ptr)))
        {
            PopulateServiceRef(service_ref, service_indx);

            ret_status = OK;
            break;
        }
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "MapCmdcServiceIdToServiceRef",
                 "ERROR: unable to find cmdc service cmdc_service_id %s", cmdc_service_id->ptr));
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name : CompareCmdcServiceId
*  Description   : Compares two service id strings
*  Parameters    : [In] const void *serv_id1
*                  [In] const void *serv_id2
*  Returns       : Boolean TRUE if match found
*
*****************************************************************************/
static BOOLEAN CompareCmdcServiceId(const void *serv_id1, const void *serv_id2)
{
    BOOLEAN service_id_match = FALSE;

    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    if((NULL != serv_id1)&&
       (NULL != serv_id2)&&
       (0 == strcmp((const char *)serv_id1, (const char *)serv_id2)))
    {
        service_id_match = TRUE;
    }

    return service_id_match;
}

/******************************************************************************
 *
 *  Function Name : MapServiceRefToCmdcServiceId
 *  Description   : Returns cmdc service id for the requested service
 *
 *  Params        : [IN]  ULONG *cmdc_service_id
 *                  [OUT] const SERVICE_REF *service_ref
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 * CQ 1490697 - Change interpretation of CMDC service id from Int to string
 ******************************************************************************/
STATUS MapServiceRefToCmdcServiceId(MEMORY_OBJECT *cmdc_service_id, const SERVICE_REF *service_ref)
{
    USHORT service_indx = 0;
    STATUS ret_status = NOT_OK;
    SERVICE_REF ref_service = {0};
    MEMORY_OBJECT *mem_obj_id = NULL;
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        for(service_indx = 0; service_indx < GetServListCountActualArray(); service_indx++)
        {
            GetServiceRefbyIndex( service_indx, &ref_service);

            if(OK == CompareServiceRef(service_ref, &ref_service))
            {
                mem_obj_id = GetCMDCServiceId(service_indx);

                CopyMemoryObject(cmdc_service_id, mem_obj_id);

                ret_status = OK;
                break;
            }
        }

        SERVICE_LIST_SEM_POST();
    }
    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "MapServiceRefToCmdcServiceId",
                 "ERROR: unable to find cmdc service serv_ref %u %u %u",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : Cal_GetRestartCatchupCapabilities
 *  Description   : Gets restart/catchup tv capabilities
 *
 *  Params        : [IN]  RESTART_CATCHUP_PROPERTY req_type
 *                  [IN]  void* req_obj
 *                  [OUT] void* resp_obj
 *  Changes       : none
 *  Returns       : STATUS  OK     success
 *                          NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_GetRestartCatchupCapabilities(RESTART_CATCHUP_PROPERTY req_type, void* req_obj, void* resp_obj)
{
    STATUS ret_status = NOT_OK;

    switch(req_type)
    {
        case RESTART_SERVICE_AVAILABILITY:
        {
            /* req_obj should be the service reference structure
               and resp_obj should be RESTART_SERVICE_PROPERTY */
            ret_status = GetRestartServiceProperty((SERVICE_REF*)req_obj,
                                                   (RESTART_SERVICE_PROPERTY*)resp_obj);

        }
        break;

        case RESTART_EVENT_AVAILABILITY:
        {
            /* Feature not supported */
            ret_status = FEATURE_NOT_SUPPORTED;
        }
        break;

        case CATCHUP_AVAILABILITY:
        {
            /* Feature not supported */
            ret_status = FEATURE_NOT_SUPPORTED;
        }
        break;

        case RESTART_SERVICE_URL:
        {
            /* req_obj should be the service reference structure
               and resp_obj should be UBYTE* */
            ret_status = GetRestartServiceUrl((SERVICE_REF*)req_obj,
                                              (UBYTE *)resp_obj);
        }
        break;

        case RESTART_EVENT_URL:
        {
            /* Feature not supported */
            ret_status = FEATURE_NOT_SUPPORTED;
        }
        break;

        default:
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "Cal_GetRestartCatchupCapabilities",
                     "Invalid request"));
        }
        break;
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : GetRestartServiceProperty
 *  Description   : Gets restart service property
 *
 *  Params        : [IN]  const SERVICE_REF* service_ref,
 *                  [OUT] RESTART_SERVICE_PROPERTY* restart_property
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
static STATUS GetRestartServiceProperty(const SERVICE_REF* service_ref,
                                        RESTART_SERVICE_PROPERTY* restart_property)
{
    USHORT indx = 0;
    STATUS ret_status = NOT_OK;
    SERVICE_REF ref_service = {0};
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        for(indx = 0; indx < GetServListCountActualArray(); indx++)
        {
            GetServiceRefbyIndex(indx, &ref_service);

            if(OK == CompareServiceRef(service_ref, &ref_service))
            {
                if(CAL_RESTART_TYPE_WINDOW == GetRestartType(indx))
                {
                    restart_property->supported = TRUE;
                    restart_property->url_length = 0;
                    restart_property->window_depth = GetRestartWindow(indx);
                    ret_status = OK;
                }

                break;
            }
        }

        SERVICE_LIST_SEM_POST();
    }
    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "GetRestartServiceProperty",
                 "restart service property not found for service_ref 0x%x 0x%x 0x%x",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : GetRestartServiceUrl
 *  Description   : Gets service url
 *
 *  Params        : [IN]  const SERVICE_REF* service_ref
 *                  [OUT] UBYTE *url
 *  Changes       : none
 *  Returns       : STATUS NOT_OK failure
 *                         OK     success
 *
 ******************************************************************************/
static STATUS GetRestartServiceUrl(const SERVICE_REF* service_ref, UBYTE *url)
{
    USHORT indx = 0;
    STATUS ret_status = NOT_OK;
    SERVICE_REF ref_service= {0};
    UBYTE err = OS_TIMEOUT ;

    /*ULive01728230*/
    SERVICE_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        for(indx = 0; indx < GetServListCountActualArray(); indx++)
        {
            GetServiceRefbyIndex(indx, &ref_service);

            if(OK == CompareServiceRef(service_ref, &ref_service))
            {
                GetRestartURI(url, indx);

                ret_status = OK;
                break;
            }
        }

        SERVICE_LIST_SEM_POST();
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "GetRestartServiceUrl",
                 "restart service property not found for service_ref 0x%x 0x%x 0x%x",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : Cal_GetServiceFromServiceListByReference
 *  Description   : Gets service url
 *
 *  Params        : [IN]  const SERVICE_REF* service_ref
 *  Changes       : none
 *  Returns       : SERVICE_LIST*
 *
 ******************************************************************************/
/* Semaphore Protection is done in the caller */
SERVICE_LIST* Cal_GetServiceFromServiceListByReference(const SERVICE_REF *service_ref)
{
    SERVICE_LIST *ret_service = NULL;
    USHORT service_indx = 0;
    SERVICE_REF ref_service = {0};

    for(service_indx = 0; service_indx < GetServListCountActualArray(); service_indx++)
    {
    GetServiceRefbyIndex(service_indx, &ref_service);

     if(OK == CompareServiceRef(service_ref, &ref_service))
        {
            ret_service = GetServiceListByRef(service_indx);
            break;
        }
    }

    if(NULL == ret_service)
    {
        CAL_MSG((CORE_SEVERITY_CAUTION,
                 INS_FILE_LINE,
                 "Cal_GetServiceFromServiceListByReference",
                 "ERROR: 0x%x 0x%x 0x%x service not found",
                 service_ref->service_id,
                 service_ref->transport_stream_id,
                 service_ref->original_network_id));
    }

    return ret_service;
}

#else /* !0 */
STATUS Cal_GetServiceName(const SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size)
{
    return (ILLEGAL_FEATURE);
}

STATUS Cal_ServiceRefToPseudoCh(const SERVICE_REF *service_ref, USHORT *ch_no)
{
    return (ILLEGAL_FEATURE);
}

STATUS Cal_GetServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    STATUS              ret_status = NOT_OK;
    DBS_SERVICE_INFO    svc_info = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    filter.serv_ref = *service_ref;
    if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info))
    {
        service_info->eitsc_flag = ((svc_info.system_flags & BIT_EIT_SCH_AVAIL)>0?1:0);
        service_info->eitpf_flag = ((svc_info.system_flags & BIT_EIT_PF_AVAIL)>0?1:0);
        service_info->free_ca_mode = ((svc_info.system_flags & BIT_FREE_CA_MODE)>0?1:0);
        service_info->running_status = ((svc_info.system_flags & BIT_RUNNING_STATUS)>>3);

        ret_status = OK;
    }
    return ret_status;
}

STATUS MapCmdcServiceIdToServiceRef(MEMORY_OBJECT *cmdc_service_id, SERVICE_REF *service_ref)
{
    return (ILLEGAL_FEATURE);
}

STATUS MapServiceRefToCmdcServiceId(MEMORY_OBJECT *cmdc_service_id, const SERVICE_REF *service_ref)
{
    return (ILLEGAL_FEATURE);
}


/*******************************************************************************
 *
 *  Function Name : Cal_GetServiceDeliveryType
 *  Description   : Gets the delivery sub type for the requested service
 *
 *  Parameters    : [IN]  const SERVICE_REF *service_ref
 *                  [OUT] CAL_SERVICE_DELIVERY_TYPE *del_type
 *
 *  Changes       :
 *
 *  Returns       : status    OK
 *                            NOT_OK
 *                            ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS Cal_GetServiceDeliveryType(const SERVICE_REF *service_ref,CAL_SERVICE_DELIVERY_TYPE *del_type)
{
    STATUS ret_status = OK;
    IP_DELIVERY_DESC_EX ip_delivery_desc = {0};

    ret_status = DBUTIL_GetCMDCService_DeliveryParams(
                    (SERVICE_REF *)service_ref, &ip_delivery_desc);
    if (OK == ret_status)
    {
        switch (ip_delivery_desc.del_type)
        {
            case HTTP_ABR_PLAYBACK:
            {
                *del_type = CAL_SERVICE_DEL_ABR;
            }
                break;
            case IP_MULTICAST_PLAYBACK:
            {
                *del_type = CAL_SERVICE_DEL_MULTICAST;
            }
                break;
            default:
            {
                *del_type = CAL_SERVICE_DEL_INVALID;
            }
                break;
        }
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : Cal_CheckServiceDeliveryTypeABR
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
STATUS Cal_CheckServiceDeliveryTypeForABR(SERVICE_REF *service_ref)
{
    STATUS ret_status = NOT_OK;
    CAL_SERVICE_DELIVERY_TYPE del_type = CAL_SERVICE_DEL_INVALID;

    if (OK == Cal_GetServiceDeliveryType(service_ref, &del_type))
    {
        if (CAL_SERVICE_DEL_ABR == del_type)
        {
            ret_status = OK;
        }
    }

    return ret_status;
}
#endif /* 0 */

