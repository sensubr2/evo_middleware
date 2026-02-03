/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Other Network Service Module                        *
*  File Name           :  ONSTORE_new.c                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Other Network Service        *
*                      :  Service cache maintanence and persistent storage    *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/
/* IMPORTANT NOTE:
   --------------
    While running this software for firs time there is a potential data loss
    scenario, which is
    (1) we are reading all the old conents
    (2) mapped in to cache
    (3) delete the old files
    (4) create the new file
    (5) write the cache data
    After (3)and before (4), if the power goes off, the old data cannot be
    retrived as the files will be deleted.
*/

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "apicagen.h"
#include "apidld.h"
#include "apicontext.h"
#include "apigui.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "istorage.h"
#include "onsim.h"
#include "blocked.h"
#include "favourites.h"
#include "autofav.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "onstore_new.h"
#include "sdbmadapter.h"
#include "clientdef.h"
#include "sdbm.h"
/*For Logger*/
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(x)  EPGE_ONSIM_DBG(x)
#else
    #define EPGE_DBG(x)
#endif
/*****************************************************************************/
/*                      STATIC FUNCTIONS DECLARATIONS                        */
/*****************************************************************************/

static STATUS AcquireFilterList( _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _out_ UBYTE* filter_list_index);

static STATUS GetNewFilteredONSList(_out_ UBYTE *filter_list_index);

static void PopulateFilterList(UBYTE filter_list_index,
    EPG_SERVICE_LIST_FILTER *srv_filter);

static void RefreshFilterList(UBYTE filter_list_index);

static void RefreshAllFilterLists(void);

static void ReleaseAllFilterLists(void);

static void ReleaseFilterList(_in_ UBYTE filter_list_index);

static STATUS RemoveAllFilteredServices(
    _in_ EPG_SERVICE_LIST_FILTER* svc_filter);

static STATUS MoveServiceAtIndex(_in_ USHORT svc_index, _in_ USHORT to_index,
    _in_ UBYTE filter_list_index);

static STATUS MoveServiceTo(_in_ USHORT svc_index, _in_ USHORT to_index,
    _in_ UBYTE filter_list_index);

static STATUS SwapServicesAt(_in_ USHORT index1, _in_ USHORT index2,
    _in_ UBYTE filter_list_index);

static STATUS RemoveServices(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services);

static STATUS ResetOtherNetworkServices(void);

static BOOLEAN IsValidRemoveOperation(_in_ DELIVERY_TYPE del_type,
    _in_ FILTERED_ONS_STORED_LIST *filterd_list);

static BOOLEAN IsValidAddOperation(_in_ DELIVERY_TYPE del_type,
    _in_ FILTERED_ONS_STORED_LIST *filterd_list);

static BOOLEAN IsServiceDelTypeMatchWithFilteredListDelTypeMask(
    _in_ DELIVERY_TYPE del_type, _in_ ULONG delivery_type_mask);

/*****************************************************************************/
/*                      GLOBAL & STATIC VARIABLES                            */
/*****************************************************************************/

/* Static Variables - Declared inside a function for easy maintanence */
static FILTERED_ONS_STORED_LIST f_filter_list[EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED];

/*****************************************************************************/
/*                  MODULE INITIALIZATION RELATED METHOD                     */
/*****************************************************************************/
void ONSTORE_InitGlobals(void)
{
    /* Local Variables */
    USHORT list_index = 0;

    memset(&f_filter_list, 0,
        sizeof(FILTERED_ONS_STORED_LIST) * EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED);

#ifdef _DEBUG
    /* Piece of Debug which gives the static memory size used for stored service
     * list management */
    {
        ULONG static_variable_size = 0;
        static_variable_size +=
            sizeof(FILTERED_ONS_STORED_LIST) * EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED;
        EPGE_DBG(("ONSTORE_InitGlobals: Total Static Variable Size Used for "
            "Stored Service List Management = [%ld] bytes [%ld] KB",
            static_variable_size, static_variable_size/1024));
    }
#endif /* _DEBUG */

    for (list_index = 0; list_index < EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED;
        list_index++)
    {
        f_filter_list[list_index].list_id = INVALID_FILTER_LIST_INDEX;
    }

    EPGE_DBG(("ONSTORE_InitGlobals: Global variables initialized "));
}

void ONSTORE_RunFlashMapper(void)
{
#ifdef FEATURE_FFS
    SDBM_API_RunONSFlashMapper();
#endif /* FEATURE_FFS */
}

STATUS ONSTORE_GetNewFilteredOtherNetworkServiceList(
    _out_ FILTERED_ONS_STORED_LIST **filtered_ons_list)
{
    STATUS status = ERROR;
    UBYTE list_index = 0;

    if(filtered_ons_list != NULL)
    {
        status = GetNewFilteredONSList(&list_index);

        EPGE_DBG(("ONSTORE_GetNewFilteredOtherNetworkServiceList: list_index[%d]",
            list_index));
        if(OK == status)
        {
            memset(&f_filter_list[list_index], 0, sizeof(FILTERED_ONS_STORED_LIST));
            f_filter_list[list_index].list_id = list_index;
            *filtered_ons_list = &f_filter_list[list_index];
        }
        else
        {
            status = ERROR;
        }
    }

    EPGE_DBG(("ONSTORE_GetNewFilteredOtherNetworkServiceList: status[%d]",
        status));
    return status;
}

STATUS ONSTORE_GetFilteredOtherNetworkStoredServiceList(
    _in_ EPG_SERVICE_LIST_FILTER *serv_filter,
    _out_ FILTERED_ONS_STORED_LIST **filtered_ons_list)
{
    STATUS status = ERROR;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    if ((serv_filter != NULL) && (filtered_ons_list != NULL))
    {
        if ((serv_filter->filter_mask & DVB_SERVICE_FILTER_MASK_NETWORK_TYPE) ==
            DVB_SERVICE_FILTER_MASK_NETWORK_TYPE)
        {
           status = GetNewFilteredONSList(&filter_list_index);
        }

        EPGE_DBG(("ONSTORE_GetFilteredOtherNetworkStoredServiceList: "
            "list_index[%d]", filter_list_index));
        if (OK == status)
        {
            PopulateFilterList(filter_list_index, serv_filter);
            *filtered_ons_list = &f_filter_list[filter_list_index];
        }
    }

    EPGE_DBG(("ONSTORE_GetFilteredOtherNetworkStoredServiceList: "
        "status[%d]", status));
    return status;
}

STATUS ONSTORE_RemoveServices(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services)
{
    STATUS status = ERROR;

    if ((NULL != filterd_list) && (NULL != num_removed_services))
    {
        status = RemoveServices(filterd_list, remove_type, num_removed_services);
    }

    EPGE_DBG(("ONSTORE_RemoveServices: status[%d]", status));
    return status;
}

STATUS ONSTORE_ResetOtherNetworkServices(void)
{
    STATUS status = ERROR;

    status = ResetOtherNetworkServices();

    EPGE_DBG(("ONSTORE_ResetOtherNetworkServices: status[%d]", status));
    return status;
}

STATUS ONSTORE_RemoveServiceByFilter( _in_ USHORT svc_index,
    _in_ EPG_SERVICE_LIST_FILTER* svc_filter)
{
    STATUS status = ERROR;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    if (NULL != svc_filter)
    {
        status = AcquireFilterList(svc_filter, &filter_list_index);
        if (status == OK)
        {
            status = ONSTORE_RemoveServiceAtIndex(svc_index,
                &f_filter_list[filter_list_index], NULL);
        }
        else
        {
            EPGE_ERROR_DBG(("ONSTORE_RemoveServiceByFilter: "
                "Unable to acquire filter - status = [%d] ", status));
        }
    }

    EPGE_DBG(("ONSTORE_RemoveServiceByFilter: status[%d]", status));
    return status;
}

STATUS ONSTORE_MoveServiceByFilter(_in_ EPG_SERVICE_LIST_FILTER *epg_filter,
    _in_ USHORT svc_index, _in_ USHORT to_index)
{
    STATUS status = ERROR;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    if (NULL != epg_filter)
    {
        if (((svc_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
            && (to_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)))
        {
            status = AcquireFilterList(epg_filter, &filter_list_index);

            EPGE_DBG(("ONSTORE_MoveServiceByFilter: filter_list_index[%d]",
                filter_list_index));
            if (status == OK)
            {
                status = MoveServiceAtIndex(svc_index, to_index, filter_list_index);
            }
            else
            {
                status = SDBM_ONS_ERROR_NO_FILTER_LIST;
                EPGE_ERROR_DBG(("ONSTORE_MoveService: "
                    "Unable to acquire filter - status = [%d] ", status));
            }
        }
        else
        {
            status = SDBM_ONS_ERROR_INVALID_INDEX;
        }
    }

    EPGE_DBG(("ONSTORE_MoveServiceByFilter: status[%d]", status));
    return status;
}

STATUS ONSTORE_MoveServiceByIndex(_in_ UBYTE filter_list_index,
    _in_ USHORT svc_index, _in_ USHORT to_index)
{
    STATUS status = ERROR;

    if ((EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED > filter_list_index) &&
        ((svc_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
        && (to_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)))
    {
        if (TRUE == f_filter_list[filter_list_index].in_use)
        {
            status = MoveServiceAtIndex(svc_index, to_index, filter_list_index);
        }
    }

    EPGE_DBG(("ONSTORE_MoveServiceByFilter: status[%d]", status));
    return status;
}

STATUS ONSTORE_SwapServicesByFilter(_in_ EPG_SERVICE_LIST_FILTER *epg_filter,
    _in_ USHORT index1, _in_ USHORT index2)
{
    STATUS status = ERROR;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    if (NULL != epg_filter)
    {
        status = AcquireFilterList(epg_filter, &filter_list_index);
        EPGE_DBG(("ONSTORE_SwapServicesByFilter: filter_list_index[%d]",
            filter_list_index));

        if(status == OK)
        {
            status = SwapServicesAt(index1, index2, filter_list_index);
        }
        else
        {
            status = SDBM_ONS_ERROR_NO_FILTER_LIST;
            EPGE_ERROR_DBG(("ENGAPIOnSimSwapServicesAt: "
                "Requested service list is not available"));
        }
    }

    EPGE_DBG(("ONSTORE_SwapServicesByFilter: status[%d]", status));
    return status;
}

STATUS ONSTORE_SwapServicesInFilterList(_in_ USHORT svc1_index,
    _in_ USHORT svc2_index, _in_ UBYTE filter_list_index)
{
    STATUS status = ERROR;

    status = SwapServicesAt(svc1_index, svc2_index, filter_list_index);

    EPGE_DBG(("ONSTORE_SwapServicesInFilterList: status[%d] filter_list_index[%d]",
        status, filter_list_index));
    return status;
}

BOOLEAN ONSTORE_FindServiceInList(_in_ LOCATOR* locator,
    _in_ EPG_SERVICE_LIST_FILTER* svc_filter, _out_ USHORT* list_index)
{
    LOCATOR stored_loc = {0};
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT cache_index = INVALID_ONS_SERVICE_INDEX;
    BOOLEAN is_stored = FALSE;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    *list_index = INVALID_ONS_SERVICE_INDEX;

    status = AcquireFilterList(svc_filter, &filter_list_index);

    if(status == OK && (TRUE == f_filter_list[filter_list_index].in_use))
    {
        for(count = 0; count < f_filter_list[filter_list_index].num_services ;
            count++)
        {
            cache_index = SERVICE_INDEX(
                f_filter_list[filter_list_index].mark_cache_index[count]);

            status = SDBM_API_GetLocatorByIndex (SDBMAdapter_GetHandle(),
                &stored_loc, cache_index, SDBM_ONSDB);

            if(status == OK)
            {
                is_stored = APPBASE_CompareDVBServiceRef(&locator->loc.srv_ref,
                    &stored_loc.loc.srv_ref);

                if(is_stored == TRUE)
                {
                    *list_index = count;
                    EPGE_DBG(("ONSTORE_FindServiceInList: Service found"
                        " at slot = [%d]", count));
                    break;
                }
            }
        }
    }

    EPGE_DBG(("ONSTORE_FindServiceInList: is_stored[%ld]", is_stored));
    return is_stored;
}

STATUS ONSTORE_RemoveAllServices(_in_ EPG_SERVICE_LIST_FILTER *epg_filter)
{
    STATUS status = ERROR;

    if (NULL != epg_filter)
    {
        if ((epg_filter->filter_mask == DVB_SERVICE_FILTER_MASK_NONE) ||
            (epg_filter->serv_type_mask == SERV_TYPE_MASK_ALL))
        {
            /* Remove all the services from the ONS cache */
            SDBM_API_RemoveONSServiceListByMask(SDBMAdapter_GetHandle(),
                COMMIT_OPER_DELETE_ALL);

            SDBM_API_ResetONSPCNMapTable(SDBMAdapter_GetHandle());
            SDBM_API_MarkAllSlotsInONSPCNMapTable(SDBMAdapter_GetHandle());

            EPGE_DBG(("ENGAPIOnSimRemoveAllServices: All the services are removed"));

            /* Destroy all the filter lists created. */
            ReleaseAllFilterLists();
            status = OK;
        }
        else
        {
            /* Remove only the filtered services */
            status = RemoveAllFilteredServices(epg_filter);
        }
    }

    EPGE_DBG(("ONSTORE_RemoveAllServices: status[%d]", status));
    return status;
}

STATUS ONSTORE_CommitDB(void)
{
    STATUS status = ERROR;

    status = SDBM_API_CommitList(SDBMAdapter_GetHandle(), NULL, SDBM_ONSDB);
    if (OK == status)
    {
        /* Update all Filtered Service Lists after a successful commit. */
        RefreshAllFilterLists();
    }

    EPGE_DBG(("ONSTORE_CommitDB: status[%d]", status));
    return status;
}

void ONSTORE_RefreshAllFilterLists(void)
{
    /* Update all Filtered Service Lists after a successful commit. */
    RefreshAllFilterLists();
    EPGE_DBG(("ONSTORE_RefreshAllFilterLists: done"));
}

STATUS ONSTORE_RemoveServiceAtIndex(_in_ USHORT service_index,
    _in_ FILTERED_ONS_STORED_LIST *filterd_list, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    USHORT slot_num = INVALID_ONS_SERVICE_INDEX;
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_MAX;

    if (filterd_list != NULL)
    {
        EPGE_DBG(("ONSTORE_RemoveServiceAtIndex: service_index = [%d] \n",
            service_index));

        if (filterd_list->in_use == TRUE)
        {
            if (service_index < filterd_list->num_services)
            {
                slot_num = SERVICE_INDEX(
                    filterd_list->mark_cache_index[service_index]);

                /* If valid pointer is provided, the removed service will be
                 * returned */
                if (serv_info != NULL)
                {
                    status = SDBM_API_GetEPGServiceInfoByIndex(
                        SDBMAdapter_GetHandle(), serv_info, slot_num, SDBM_ONSDB);
                }

                status = SDBM_API_GetONSServiceDeliveryType(SDBMAdapter_GetHandle(),
                            slot_num, &delivery_type);

                if(IsValidRemoveOperation(delivery_type, filterd_list) == TRUE)
                {
                    status = SDBM_API_RemoveChannelAtIndex(SDBMAdapter_GetHandle(),
                        slot_num, SDBM_ONSDB);

                    EPGE_DBG(("ONSTORE_RemoveServiceAtIndex: "
                        "SDBM_API_RemoveChannelAtIndex: status= %d",status));
                }
                else
                {
                    /* Invalid Index */
                    status = SDBM_ONS_ERROR_INVALID_DEL_MASK;
                    EPGE_ERROR_DBG(("ONSTORE_RemoveServiceAtIndex: "
                        "ONS_INVALID_DEL_MASK"));
                }

                if (OK == status)
                {
                    /* Update the filter array */
                    RefreshFilterList(filterd_list->list_id);

                    /* Update Pseudo Channel Numbers */
                    SDBM_API_UpdateONSPCNMapTable(SDBMAdapter_GetHandle());
                }
            }
            else
            {
                /* Invalid Index */
                status = SDBM_ONS_ERROR_INVALID_INDEX;
                EPGE_ERROR_DBG(("ONSTORE_RemoveServiceAtIndex: "
                    "SDBM_ONS_ERROR_INVALID_INDEX"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ONSTORE_RemoveServiceAtIndex: Filter Index Not in use"));
        }
    }

    EPGE_DBG(("ONSTORE_RemoveServiceAtIndex: status[%d]", status));
    return status;
}

STATUS ONSTORE_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
    _in_ FILTERED_ONS_STORED_LIST *filterd_list,
    _out_ ONS_SERVICE_INFO *epg_svc_info)
{
    STATUS status = ERROR;
    USHORT slot_num = INVALID_ONS_SERVICE_INDEX;
    DELIVERY_TYPE delivery_type = DELIVERY_TYPE_MAX;

    if ((NULL != epg_svc_info) && (loc != NULL) && (filterd_list != NULL) &&
        (service_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
    {
        EPGE_DBG(("ONSTORE_AddServiceAtIndex: Locator [%d:%d:%d] at index = [%d] ",
            loc->loc.srv_ref.service_id, loc->loc.srv_ref.transport_stream_id,
            loc->loc.srv_ref.original_network_id, service_index));

        if (filterd_list->in_use == TRUE)
        {
            status = ONSIM_GetServiceInfo(loc, epg_svc_info);

            if (status == OK)
            {
                 SDBM_API_GetONSStoredDeliveryType(epg_svc_info->desc_info.desc.tag,
                        &delivery_type);

                if (IsValidAddOperation(delivery_type, filterd_list)
                        == TRUE)
                {
                    /* Set at the given index */
                    if (service_index < filterd_list->num_services)
                    {
                        /* CHECK: Dogan EPG needs fix here as per old implementation */
                        if (filterd_list->epg_service_filter.list_type ==
                            EPG_SERVICE_LIST_TYPE_MANUAL)
                        {
                            slot_num = SERVICE_INDEX(
                                filterd_list->mark_cache_index[service_index]);
                            status = SDBM_API_UpdateServiceInDB(SDBMAdapter_GetHandle(),
                                epg_svc_info, slot_num, SDBM_ONSDB);
                            if(status != OK)
                            {
                                EPGE_ERROR_DBG(("ONSTORE_AddServiceAtIndex: "
                                    "SetStoredServiceAtSlot returned error - status = [%d]",
                                    status));
                            }
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("ONSTORE_AddServiceAtIndex: Operation "
                                "Not Allowed for auto list - service_index = [%d] "
                                "filterd_list->num_services = [%d] ",
                                service_index, filterd_list->num_services));
                        }
                    }
                    /* Append service to the list */
                    else if (service_index == filterd_list->num_services)
                    {
                        /* Append new service to the cache list */
                        status = SDBM_API_AppendNewServiceInDB(SDBMAdapter_GetHandle(),
                            epg_svc_info, &slot_num, SDBM_ONSDB);

                        EPGE_DBG(("ONSTORE_AddServiceAtIndex: "
                            "ONSTORE_AddOtherNetworkService: status= %d", status));

                        if (status == OK)
                        {
                            filterd_list->mark_cache_index[service_index] = slot_num;
                            filterd_list->num_services++;
                        }
                    }
                    else
                    {
                        /* Can't insert service at the given index */
                        status = SDBM_ONS_ERROR_INVALID_INDEX;
                        EPGE_ERROR_DBG(("ONSTORE_AddServiceAtIndex: INVALID_INDEX"));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("ONSTORE_AddServiceAtIndex: either "
                        "ONS_INVALID_DEL_MASK or ONS_INVALID_INDEX"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ONSTORE_AddServiceAtIndex: Unable to get the "
                    "service info - status = [%d] ", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ONSTORE_AddServiceAtIndex: Filtered list is not in use "));
        }
    }

    EPGE_DBG(("ONSTORE_AddServiceAtIndex: status[%d]", status));
    return status;
}

STATUS ONSTORE_AddServiceAtFilteredList(_in_ LOCATOR* loc, _in_ USHORT svc_index,
    _in_ EPG_SERVICE_LIST_FILTER* svc_filter, _out_ ONS_SERVICE_INFO *epg_svc_info)
{
    STATUS status = ERROR;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    if ((NULL != epg_svc_info) && (NULL != loc) && (NULL != svc_filter))
    {
        status = AcquireFilterList(svc_filter,
            &filter_list_index);

        if (status == OK)
        {
            status = ONSTORE_AddServiceAtIndex(loc, svc_index,
                &f_filter_list[filter_list_index], epg_svc_info);
        }
        else
        {
            EPGE_ERROR_DBG(("ONSTORE_AddServiceAtFilteredList: Unable to acquire "
                "filter - status = [%d] ", status));
        }
    }

    EPGE_DBG(("ONSTORE_AddServiceAtFilteredList: status[%d]", status));
    return status;
}

STATUS ONSTORE_GetSlotFromFilterList (_in_ USHORT filt_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *svc_filter, _out_ USHORT *serv_index)
{
    STATUS status = ERROR;
    USHORT service_index = 0;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    status = AcquireFilterList(svc_filter, &filter_list_index);

    if ((status == OK) &&
        (f_filter_list[filter_list_index].in_use == TRUE) &&
        (service_index < f_filter_list[filter_list_index].num_services))
    {
        *serv_index = SERVICE_INDEX(
            f_filter_list[filter_list_index].mark_cache_index[filt_list_index]);
    }

    EPGE_DBG(("ONSTORE_GetSlotFromFilterList: status[%d]", status));
    return status;
}

STATUS ONSTORE_CreateStoredServiceList(EPG_SERVICE_LIST_FILTER* svc_filter,
    ULONG* list_size)
{
    DVB_SERVICE_FILTER_MASK svc_filter_mask = DVB_SERVICE_FILTER_MASK_NONE;
    STATUS status = ERROR;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    if ((svc_filter == NULL) || (list_size == NULL))
    {
        EPGE_ERROR_DBG(("ONSTORE_CreateStoredServiceList: Invalid Paramters."));
        return ERROR;
    }

    svc_filter_mask = svc_filter->filter_mask;

    if ((svc_filter_mask == DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) ||
         (svc_filter_mask == DVB_SERVICE_FILTER_MASK_NONE))
    {
        /* List Sub Type is supported only in master list implementation. */
        /* Stored list sub type is hard coded to VALID bacause EPG
           should not bother about invalid services, for EPG there are
           only valid services exist. */
        svc_filter->list_sub_type = ONS_USER_LIST_SUB_TYPE_VALID;

        /* Get the filtered array used for the required filtered list */
        status = AcquireFilterList(svc_filter, &filter_list_index);

        if (status == OK)
        {
            /* Fill the filter array with proper slot numbers */
            /* Temporary Fix:
            if (!ons->filter_list[filter_list_index]->in_use) */
            {
                PopulateFilterList(filter_list_index, svc_filter);
            }

            *list_size = f_filter_list[filter_list_index].num_services;
        }
    }

    EPGE_DBG(("ONSTORE_CreateStoredServiceList: status[%d]", status));
    return status;
}

STATUS ONSTORE_DestroyStoredServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ USHORT user_list_type)
{
    STATUS status = ERROR;
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    if (srv_filter != NULL)
    {
        status = AcquireFilterList(srv_filter, &filter_list_index);
        if (status == OK)
        {
            f_filter_list[filter_list_index].in_use = FALSE;
        }
    }

    EPGE_DBG(("ONSTORE_DestroyStoredServiceList: status[%d]", status));
    return status;
}

BOOLEAN ONSTORE_IsValidServiceRef(_in_ SERVICE_REF* serv_ref)
{
    BOOLEAN is_valid = TRUE;

    if (((serv_ref->service_id == 0) &&
         (serv_ref->transport_stream_id == 0)&&
         (serv_ref->original_network_id == 0) ) ||
        ((serv_ref->service_id == 0xffff) &&
         (serv_ref->transport_stream_id == 0xffff)&&
         (serv_ref->original_network_id == 0xffff)))
    {
        is_valid = FALSE;
    }

    return is_valid;
}

/* Returns the index of Filter List with given user_list_type & Service Type Mask,
 * if available. Otherwise returns the index of a Filter List which is free to use.
 */
static STATUS AcquireFilterList( _in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _out_ UBYTE* filter_list_index)
{
    STATUS status           = ERROR;
    UBYTE fltr_list_index       = INVALID_FILTER_LIST_INDEX;
    BOOLEAN filter_list_found   = FALSE;

    /* Check if the required filtered service list is already available */
    for (fltr_list_index=0; fltr_list_index < EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED &&
        !filter_list_found; fltr_list_index++)
    {
        if ((TRUE == f_filter_list[fltr_list_index].in_use) &&
           (f_filter_list[fltr_list_index].epg_service_filter.list_type ==
                srv_filter->list_type) &&
           (f_filter_list[fltr_list_index].list_id == INVALID_FILTER_LIST_INDEX))
        {
            switch(srv_filter->list_type)
            {
                case EPG_SERVICE_LIST_TYPE_AUTO:
                    if (f_filter_list[fltr_list_index].epg_service_filter.serv_type_mask
                       == srv_filter->serv_type_mask)
                    {
                        *filter_list_index = fltr_list_index;
                        filter_list_found = TRUE;
                    }
                    break;
                case EPG_SERVICE_LIST_TYPE_MANUAL:
                    *filter_list_index = fltr_list_index;
                    filter_list_found = TRUE;
                    break;
                default: /* Not reachable block */
                    EPGE_ERROR_DBG(("AcquireFilterList: Invalid List Type"));
                    break;
            }
        }
    }

    /* Check if any filter list is free */
    if (!filter_list_found)
    {
        for (fltr_list_index=0;
            fltr_list_index < EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED &&
            !filter_list_found; fltr_list_index++)
        {
            if (!f_filter_list[fltr_list_index].in_use)
            {
                *filter_list_index = fltr_list_index;
                filter_list_found = TRUE;
                EPGE_DBG(("AcquireFilterList: Filtered List found"));
            }
        }
    }

    if (filter_list_found)
    {
        status = OK;
    }

    return status;
}

/*Function to get the index of new Filtered ONS ServiceList from
 * ONS ServiceList array.
 1. AcquireFilterList() would be used for filter_list allocation when service list
    is created through older implementation using ENGAPIOnSimCreateServiceListCache().
    *Older implementation doesn't support destroying the filter list.
    Thus, a filter_list is shared for all the service lists with the
    same service filter.

 2. When list is created through Master List, ons->filter_list will not be shared
    across multiple service list. There may exist multiple filter lists with
    same filter, being used by distinct service lists of ServiceQuery module.
    filter_list is freed, when corresponding service list is destroyed by application.

 3. filter_list allocated using AcquireFilterList() for older implementation will
    not allocated for service list created through ServiceQuery module (Master List).

*/
static STATUS GetNewFilteredONSList(_out_ UBYTE *filter_list_index)
{
    BOOLEAN filter_list_found = FALSE;
    STATUS  status          = ERROR;
    UBYTE   list_index      = 0;

    for (list_index=0; list_index < EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED &&
        !filter_list_found; list_index++)
    {
        if (!f_filter_list[list_index].in_use)
        {
            filter_list_found = TRUE;
            *filter_list_index = list_index;
            f_filter_list[list_index].list_id = list_index;
        }
    }

    if (TRUE == filter_list_found)
    {
        status = OK;
        EPGE_DBG(("GetNewFilteredONSList: Filter List Index [%d]",
            *filter_list_index));
    }
    else
    {
        status = SDBM_ONS_ERROR_NO_FILTER_LIST;
        EPGE_ERROR_DBG(("GetNewFilteredONSList:"
            "Requested service list is not available"));
    }
    return status;
}

/* Generates the Filter List, for given Service type.
 * Fills in with the slot indexes of Services with given Service type.
 * Used for creating Filtered Service Lists.
 */
static void PopulateFilterList(UBYTE filter_list_index,
    EPG_SERVICE_LIST_FILTER *srv_filter)
{
    SDBM_FILTERED_LIST filtered_list = {0};
    LIST_SORT_CRITERIA sort_criteria = {0};

    USHORT filtered_svc_count = 0;
    USHORT cache_index = 0;
    USHORT max_services = 0;

    UBYTE list_id = 0;

    EPGE_DBG(("PopulateFilterList: filter list index = [%d] ", filter_list_index));

    list_id = f_filter_list[filter_list_index].list_id;

    /* Reset all the previous values in Filter List */
    memset(&f_filter_list[filter_list_index], 0, sizeof(FILTERED_ONS_STORED_LIST));

    /* Fill filter array with proper cache indexes numbers*/
    if(srv_filter->list_type == EPG_SERVICE_LIST_TYPE_MANUAL)
    {
        /* Add all services to filter_array */
        max_services = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;
        for(cache_index=0, filtered_svc_count=0; cache_index < max_services;
            cache_index++)
        {
            f_filter_list[filter_list_index].mark_cache_index[filtered_svc_count++]
                = cache_index;
        }
    }
    else
    {
        filtered_list.cache_index = f_filter_list[filter_list_index].mark_cache_index;
        filtered_list.num_services = EPGE_MAX_OTHER_NETWORK_SERVICES_STORED;

        SDBM_API_CreateFilteredList(SDBMAdapter_GetHandle(), &filtered_list,
            srv_filter, &sort_criteria, SDBM_ONSDB);

        filtered_svc_count = filtered_list.num_services;
    }

    /* Put other properties of filter array and lock it for furthur usage */
    f_filter_list[filter_list_index].num_services = filtered_svc_count;
    f_filter_list[filter_list_index].epg_service_filter = *srv_filter;
    f_filter_list[filter_list_index].in_use = TRUE;
    f_filter_list[filter_list_index].list_id = list_id;

    EPGE_DBG(("PopulateFilterList: filter_list_index = [%d] "
        "num of filtered services = [%d]", filter_list_index,
        f_filter_list[filter_list_index].num_services));
}

/* Updates the given filter list */
static void RefreshFilterList(UBYTE filter_list_index)
{
    EPG_SERVICE_LIST_FILTER epg_serv_filter = {0};

    epg_serv_filter = f_filter_list[filter_list_index].epg_service_filter;
    if (f_filter_list[filter_list_index].in_use)
    {
        PopulateFilterList(filter_list_index,
            &epg_serv_filter);
    }
}

/* Re-populates all Filter Lists being used.
    Called once changes to the Other Network Service Information are committed. */
static void RefreshAllFilterLists(void)
{
    UBYTE filter_list_index;
    for(filter_list_index=0; filter_list_index < EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED
        && f_filter_list[filter_list_index].in_use; ++filter_list_index)
    {
        RefreshFilterList(filter_list_index);
    }
    EPGE_DBG(("RefreshAllFilterLists: All Other Netowork filter lists are refreshed"));

}

/* Frees all Filter Lists, so that they can be used for furthur creation of
 * Service Lists */
static void ReleaseAllFilterLists(void)
{
    UBYTE filter_list_index = INVALID_FILTER_LIST_INDEX;

    for(filter_list_index=0; filter_list_index < EPGE_MAX_ONS_SERVICE_LISTS_SUPPORTED;
        ++filter_list_index)
    {
        ReleaseFilterList(filter_list_index);
    }

    EPGE_DBG(("ReleaseAllFilterLists: All Other Netowork filter lists are released"));
}

/* Frees the Filter List with given index, so that it can be used for further
 * creation of Service Lists */
static void ReleaseFilterList(_in_ UBYTE filter_list_index)
{
    /*ons->filter_list[filter_list_index]->in_use = FALSE;*/
    /* Safe to initialise num_services to Zero */
    f_filter_list[filter_list_index].num_services = 0;
}

static STATUS RemoveAllFilteredServices(
    _in_ EPG_SERVICE_LIST_FILTER* svc_filter)
{
    STATUS  status              = ERROR;
    UBYTE   filter_list_index   = INVALID_FILTER_LIST_INDEX;
    USHORT  slot_num            = INVALID_ONS_SERVICE_INDEX;
    USHORT  svc_index           = 0;

    status = AcquireFilterList(svc_filter, &filter_list_index);

    if ((status == OK) && (f_filter_list[filter_list_index].in_use == TRUE))
    {
        for (svc_index=0 ;
            svc_index < f_filter_list[filter_list_index].num_services;
            svc_index++)
        {
            slot_num = SERVICE_INDEX(
                f_filter_list[filter_list_index].mark_cache_index[svc_index]);

            status = SDBM_API_RemoveChannelAtIndex(SDBMAdapter_GetHandle(),
                slot_num, SDBM_ONSDB);
        }
    }
    else
    {
        /* Requested Service list is not available. */
        EPGE_ERROR_DBG(("RemoveAllFilteredServices: "
            "Invalid filter or user list type"));
        status = SDBM_ONS_ERROR_NO_FILTER_LIST;
    }

    if(status == OK)
    {
        /* Update the filter array */
        ReleaseFilterList(filter_list_index);

        /* Update Pseudo Channel Numbers */
        SDBM_API_UpdateONSPCNMapTable(SDBMAdapter_GetHandle());

        EPGE_DBG(("RemoveAllFilteredServices: All services are removed"));
    }

    return status;
}

static STATUS MoveServiceAtIndex(_in_ USHORT svc_index, _in_ USHORT to_index,
    _in_ UBYTE filter_list_index)
{

    STATUS status = ERROR;

    EPGE_DBG(("MoveServiceAtIndex: Parameters: Move service from [%d] to [%d] "
        "in filter_list_index = [%d]", svc_index, to_index, filter_list_index));

    /* Check for Error Condition */
    if (svc_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED &&
        to_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
    {
        if(svc_index > to_index)
        {
            /* MoveServiceTo() places service at 'svc_index' before service at
             * 'to_index' */
            status = MoveServiceTo(svc_index, to_index, filter_list_index);
            EPGE_DBG(("MoveServiceAtIndex: Move Service status = [%d]", status));
        }
        else if(svc_index < to_index)
        {
            status = MoveServiceTo(svc_index, to_index+1, filter_list_index);
            EPGE_DBG(("MoveServiceAtIndex: Move Service status = [%d]", status));
        }
        else if(svc_index == to_index)
        {
            /* Do nothing*/
            EPGE_DBG(("MoveServiceAtIndex: From and To index are same"));
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MoveServiceAtIndex: Invalid Service Index."));
    }

    return status;
}

/* Moves the service at index 'svc_index' to an index before service at the index
 * 'to_index' in the list */
static STATUS MoveServiceTo(_in_ USHORT svc_index, _in_ USHORT to_index,
    _in_ UBYTE filter_list_index)
{
    STATUS status = ERROR;
    USHORT  curr_svc_slot   = INVALID_ONS_SERVICE_INDEX;
    USHORT  dest_slot       = INVALID_ONS_SERVICE_INDEX;
    BOOLEAN is_moving_to_last = FALSE;

    EPGE_DBG(("MoveServiceTo: from index = [%d] to index = [%d]", svc_index,
        to_index));

    /* Check for Error Condition */
    if ((svc_index < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED &&
        to_index <= EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
    {
        if (f_filter_list[filter_list_index].in_use)
        {
            if (svc_index < f_filter_list[filter_list_index].num_services &&
                to_index <= f_filter_list[filter_list_index].num_services)
            {
                /* Get the slot number at which the service is stored */
                curr_svc_slot = SERVICE_INDEX(
                    f_filter_list[filter_list_index].mark_cache_index[svc_index]);
                if(to_index == f_filter_list[filter_list_index].num_services)
                {
                    /* If to_index is the last index of the service list, make
                     * the next service in the cache as the dest_slot, before
                     * which the given service has to be moved to, there by making
                     * the given service as the last service in the service list.*/
                    if( to_index > 0)
                    {
                        dest_slot = SERVICE_INDEX(
                        f_filter_list[filter_list_index].mark_cache_index[to_index-1]);
                        is_moving_to_last = TRUE;
                    }
                }
                else
                {
                    dest_slot = SERVICE_INDEX(
                        f_filter_list[filter_list_index].mark_cache_index[to_index]);
                }

                status = SDBM_API_MoveService(SDBMAdapter_GetHandle(),
                    curr_svc_slot, dest_slot, SDBM_ONSDB,is_moving_to_last);
            }
            else
            {
                status = SDBM_ONS_ERROR_INVALID_INDEX;
                EPGE_ERROR_DBG(("MoveServiceTo: Invalid service index "));
            }
        }
        else
        {
            status = SDBM_ONS_ERROR_FILTER_LIST_NOT_IN_USE;
            EPGE_ERROR_DBG(("MoveServiceTo: Filter List not in use."));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MoveServiceTo: Service index out of bounds - "
            "Max service = [%d]", EPGE_MAX_OTHER_NETWORK_SERVICES_STORED));
    }

    return status;
}

static STATUS SwapServicesAt(_in_ USHORT index1, _in_ USHORT index2,
    _in_ UBYTE filter_list_index)
{
    STATUS status = ERROR;
    USHORT  svc1_slot = INVALID_ONS_SERVICE_INDEX;
    USHORT  svc2_slot = INVALID_ONS_SERVICE_INDEX;

    EPGE_DBG(("SwapServicesAt: Paramter: Swap Service index between [%d] and [%d]"
        " in filter_list_index = [%d]", index1, index2, filter_list_index));

    /* Check for Error Condition */
    if ((index1 < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
        && (index2 < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED))
    {
        if (f_filter_list[filter_list_index].in_use)
        {
            if (index1 < f_filter_list[filter_list_index].num_services &&
                index2 < f_filter_list[filter_list_index].num_services)
            {
                svc1_slot = SERVICE_INDEX(f_filter_list[filter_list_index].
                    mark_cache_index[index1]);
                svc2_slot = SERVICE_INDEX(f_filter_list[filter_list_index].
                    mark_cache_index[index2]);

                status = SDBM_API_SwapServicesAt(SDBMAdapter_GetHandle(),
                    svc1_slot, svc2_slot, SDBM_ONSDB);

                EPGE_DBG(("SwapServicesAt: Service 1 slot = [%d] Service 2 slot = [%d]",
                    svc1_slot, svc2_slot));
            }
            else
            {
                EPGE_ERROR_DBG(("SwapServicesAt: Invalid Service Index"));
                status = SDBM_ONS_ERROR_INVALID_INDEX;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("SwapServicesAt: Filter List not in use."));
            status = SDBM_ONS_ERROR_FILTER_LIST_NOT_IN_USE;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("SwapServicesAt: Invalid Service Index."));
        status = SDBM_ONS_ERROR_INVALID_INDEX;
    }

    return status;
}

static STATUS RemoveServices(_in_ FILTERED_ONS_STORED_LIST *filterd_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services)
{
    USHORT          slot_num    = INVALID_ONS_SERVICE_INDEX;
    USHORT          svc_index   = 0;
    USHORT          list_size   = 0;
    USHORT          mark_catch_idx  = 0;
    STATUS          status = ERROR;
    BOOLEAN         is_marked   = FALSE;

    if (filterd_list->in_use == TRUE)
    {
        list_size = filterd_list->num_services;

        EPGE_DBG(("RemoveServices: Remove Type[%d] List size[%d]",
            remove_type, list_size));


        if ((remove_type == REMOVE_ALL_SERVICES) &&
            (filterd_list->epg_service_filter.serv_type_mask == SERV_TYPE_MASK_ALL))
        {
            /* Remove all the services from the ONS cache */
            SDBM_API_RemoveONSServiceListByMask(SDBMAdapter_GetHandle(),
                COMMIT_OPER_DELETE_ALL);

            SDBM_API_ResetONSPCNMapTable(SDBMAdapter_GetHandle());
            SDBM_API_MarkAllSlotsInONSPCNMapTable(SDBMAdapter_GetHandle());

            EPGE_DBG(("RemoveServices: All the services are removed"));

            /* Destroy all the filter lists created. */
            ReleaseAllFilterLists();

            *num_removed_services = list_size;

            status = OK;
        }
        else
        {
            for (svc_index = 0; svc_index < list_size; svc_index++)
            {
                mark_catch_idx = filterd_list->mark_cache_index[svc_index];
                slot_num = SERVICE_INDEX(mark_catch_idx);
                is_marked   = IS_SERVICE_MARKED(mark_catch_idx);

                EPGE_DBG(("RemoveServices: Slot No[%d] Mark State[%d]",
                    slot_num, is_marked));

                if ((remove_type == REMOVE_ALL_SERVICES) ||
                    ((remove_type == REMOVE_ONLY_MARKED_SERVICES) &&
                    (is_marked == TRUE)))
                {
                    status = SDBM_API_RemoveChannelAtIndex(SDBMAdapter_GetHandle(),
                        slot_num, SDBM_ONSDB);

                    EPGE_DBG(("RemoveServices: "
                        "SDBM_API_RemoveChannelAtIndex status[%d]", status));

                    if (status != OK)
                    {
                        break;
                    }

                    (*num_removed_services)++;
                }
            }
        }

        if (status == OK)
        {
            RefreshFilterList(filterd_list->list_id);

            if (remove_type == REMOVE_ALL_SERVICES)
            {
                /* Update the filter array */
                ReleaseFilterList(filterd_list->list_id);
            }

            /* Update Pseudo Channel Numbers */
            SDBM_API_UpdateONSPCNMapTable(SDBMAdapter_GetHandle());
        }
    }

    return status;
}

static STATUS ResetOtherNetworkServices(void)
{
    /* Initialise Other Network Cache with NULL Services*/
    SDBM_API_ResetDb(SDBMAdapter_GetHandle(), SDBM_ONSDB);
    SDBM_API_ResetONSPCNMapTable(SDBMAdapter_GetHandle());

    SDBM_API_MarkAllSlotsInONSPCNMapTable(SDBMAdapter_GetHandle());

    EPGE_DBG(("ResetOtherNetworkServices: Other Network Service list is reset"));

    /* Destroy all the filter lists created. */
    ReleaseAllFilterLists();

    return OK;
}

static BOOLEAN IsServiceDelTypeMatchWithFilteredListDelTypeMask(
    _in_ DELIVERY_TYPE del_type, _in_ ULONG delivery_type_mask)
{
    BOOLEAN is_matched = FALSE;

    switch (del_type)
    {
#ifdef FEATURE_SATELLITE_SUPPORT
        case DELIVERY_TYPE_SATELLITE:
            if ((delivery_type_mask & SERVICE_DELIVERY_TYPE_SAT)
                == SERVICE_DELIVERY_TYPE_SAT)
            {
                is_matched = TRUE;
            }
            break;
#endif /* FEATURE_SATELLITE_SUPPORT */

#ifdef FEATURE_CABLE_SUPPORT
        case DELIVERY_TYPE_CABLE:
            if ((delivery_type_mask & SERVICE_DELIVERY_TYPE_CABLE)
                == SERVICE_DELIVERY_TYPE_CABLE)
            {
                is_matched = TRUE;
            }
            break;
#endif /* FEATURE_CABLE_SUPPORT */

#ifdef FEATURE_TERRESTRIAL_SUPPORT
        case DELIVERY_TYPE_TERRESTRIAL:
        case DELIVERY_TYPE_TERRESTRIAL2:
            if ((delivery_type_mask & SERVICE_DELIVERY_TYPE_TERRESTRIAL)
                == SERVICE_DELIVERY_TYPE_TERRESTRIAL)
            {
                is_matched = TRUE;
            }
            break;

        case DELIVERY_TYPE_ISDB_TERRESTRIAL:
            if ((delivery_type_mask & SERVICE_DELIVERY_TYPE_ISDB_TERRESTRIAL)
                == SERVICE_DELIVERY_TYPE_ISDB_TERRESTRIAL)
            {
                is_matched = TRUE;
            }
            break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case DELIVERY_TYPE_ATSC_TERRESTRIAL:
            if ((delivery_type_mask & SERVICE_DELIVERY_TYPE_ATSC_TERRESTRIAL)
                == SERVICE_DELIVERY_TYPE_ATSC_TERRESTRIAL)
            {
                is_matched = TRUE;
            }
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */
#endif /* FEATURE_TERRESTRIAL_SUPPORT */

        default :
            break;
    }

    return is_matched;
}

static BOOLEAN IsValidAddOperation(_in_ DELIVERY_TYPE del_type,
    _in_ FILTERED_ONS_STORED_LIST *filterd_list)
{
    BOOLEAN is_matched = FALSE;
    BOOLEAN is_limit_exceeds = FALSE;
    BOOLEAN is_valid_operation = FALSE;

    if ((filterd_list->epg_service_filter.filter_mask&
            DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
                == (DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE))
    {
        is_matched = IsServiceDelTypeMatchWithFilteredListDelTypeMask(del_type,
            filterd_list->epg_service_filter.delivery_type_mask);

        SDBM_API_CheckONSMaxStoredLimitExceeds(SDBMAdapter_GetHandle(), del_type,
            &is_limit_exceeds);

        /*Check for the number of stored services of delivery type and allow only if
        there is a place to store the service  and it also checks for the type of service
        (delivery type) and type of the list (delivery_type_mask) */
        if ((is_matched == TRUE) && (is_limit_exceeds == FALSE))
        {
            is_valid_operation = TRUE;
        }
    }
    else
    {
        is_valid_operation = TRUE;
    }

    return is_valid_operation;
}

static BOOLEAN IsValidRemoveOperation(_in_ DELIVERY_TYPE del_type,
    _in_ FILTERED_ONS_STORED_LIST *filterd_list)
{
    BOOLEAN is_valid_operation = FALSE;

    if ((filterd_list->epg_service_filter.filter_mask&
            DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE)
                == (DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE))
    {
        is_valid_operation = IsServiceDelTypeMatchWithFilteredListDelTypeMask(
                del_type, filterd_list->epg_service_filter.delivery_type_mask);
    }
    else
    {
        is_valid_operation = TRUE;
    }
    return is_valid_operation;
}


