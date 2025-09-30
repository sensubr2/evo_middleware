/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  SI Service Event Module                             *
*  File Name           :  dp_dvbsim.c                                         *
*  Author              :  Devendhiran Subbaiah                                *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.47  $$Author:   dipankard  $$Date:   Jul 19 2007 17:17:54 $ *
*                                                                             *
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

#include <time.h>
#include <string.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#include "service_common.h"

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

#include "sqlite3.h"

/* Girgit */
#include "gimtypes.h"

#include "lpsapi_common.h"

/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "stream.h"
#include "corestubs.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "system.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "appmgr.h"
#include "appvod.h"
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

#include "blocked.h"
#include "biss.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"

#include "system_common.h"
#include "db_client_api.h"
#include "service_api.h"
#include "dp_api.h"

#include "dbutil.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_DVBSIM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
/* Method checks the deliver type of the service and if it's SERVICE_DELIVERY_TYPE_IP then
it sets the epg_info flag to "NON_RECORDABLE_MASK" */
static STATUS SetEPGInfoBitsForOTTIPService(_in_ LOCATOR *serv_locator,
    _out_ UBYTE *epg_info, _in_ USHORT *info_buffer_length);
#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/


/*
 * ENGAPIDvbSimGetServiceType: gets a service ref. If the service is in the BAT
 * service table then the service type is retreived from the BAT service table,
 * otherwise the fuction GetServiceTypeFromCore is called
 */
STATUS ENGAPIDvbSimGetServiceType(_in_ LOCATOR *serv_loc,
        _out_ SERVICE_TYPE *service_type)
{
    STATUS              status = ERROR;
    DVB_SERVICE_INFO    service_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceType"));

    if((serv_loc != NULL) && (service_type != NULL))
    {
        status = DVBSIM_getDVBServiceInfo(serv_loc, &service_info);
        if (status == OK)
        {
            *service_type = service_info.serv_type;
        }
        else
        {
            EPGE_DBG(("NOTICE:DVBSIM_getDVBServiceInfo Failed"));
        }
    }
    EPGE_EXIT_DBG((" ENGAPIDvbSimGetServiceType status = %d",status));

    return status;
}

STATUS ENGAPIDvbSimGetServiceInfo(_in_ LOCATOR *serv_loc,
        _out_ DVB_SERVICE_INFO *service_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceInfo"));

    if ((serv_loc != NULL) && (service_info != NULL))
    {
        status = DVBSIM_getDVBServiceInfo(serv_loc, service_info);
    }
    EPGE_EXIT_DBG((" ENGAPIDvbSimGetServiceInfo status = %d",status));

    return status;
}

STATUS ENGAPIDvbSimGetIPServiceDeliveryInfo(_in_ SERVICE_REF *service_ref,
	                                      _out_ IP_DELIVERY_DESC_EX *ip_delivery_desc)
{
    STATUS status = OK;

    status = DBUTIL_GetCMDCService_DeliveryParams(
                    (SERVICE_REF *)service_ref, ip_delivery_desc);

    return status;
}

#ifdef FEATURE_EPG_COLOURING
STATUS ENGAPIDvbSimGetServiceInfoExtn(_in_ LOCATOR *loc,
    _out_ DVB_SERVICE_INFO_EXTN *service_info_extn)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceInfoExtn"));

    if((loc != NULL) && (service_info_extn != NULL))
    {
#ifndef ENABLE_EMD_SUPPORT
        switch(loc->extra_info.cache_info.cache_type)
        {
        case LOCATOR_CACHE_TYPE_DVB_SI:
            status = SDBM_API_GetServiceInfoExtn(service_info_extn, loc->loc.srv_ref.service_id, SDBM_BATDB);
            break;
        case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
        case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
            /* service_enabled status is made TRUE by default, as this data is
               not availble for other network services. */
            service_info_extn->service_id = loc->loc.srv_ref.service_id;
            service_info_extn->ca_desc_bits = 0;
            service_info_extn->service_enabled = TRUE;
            status = OK;
            break;
        default:
            break;
        }
#else
    /* Need to implement for EMD support */
#endif
    }

    EPGE_EXIT_DBG((" ENGAPIDvbSimGetServiceInfoExtn status = %d",status));

    return status;
}
#endif

STATUS ENGAPIDvbSimGetServiceName(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_name, _in_out_ USHORT *size)
{
    STATUS status = ERROR;

    if ((NULL == serv_loc) || (NULL == serv_name) || (NULL == size))
    {
        return status;
    }

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceName"));

    status = DBUTIL_GetServiceName(serv_loc, serv_name, size);
    EPGE_DBG(("ENGAPIDvbSimGetServiceName: DBUTIL_GetServiceName: status[%d] "
            "serv_name[%s] size[%d]", status, serv_name, *size));

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceName"));
    return status;
}

STATUS ENGAPIDvbSimGetServiceProviderName(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_provider, _in_out_ USHORT *size)
{
    STATUS status = ERROR;

    if ((NULL == serv_provider) || (NULL == size))
    {
        return status;
    }
    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceProviderName"));

    status = DBUTIL_GetServiceProviderName(serv_loc, serv_provider, size);
    EPGE_DBG(("ENGAPIDvbSimGetServiceProviderName: "
        "DBUTIL_GetServiceProviderName: status[%d] serv_provider[%s] size[%d]",
        status, serv_provider, *size));

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceProviderName"));
    return status;
}

STATUS ENGAPIDvbSimGetServiceDescription(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_desc, _in_out_ USHORT *size)
{
    STATUS status = ERROR;

    if ((NULL == serv_loc) || (NULL == serv_desc) || (NULL == size))
    {
        return status;
    }
    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceDescription"));

    status = DBUTIL_GetServiceDescription(serv_loc, serv_desc, size);
    EPGE_DBG(("ENGAPIDvbSimGetServiceDescription: "
        "DBUTIL_GetServiceDescription: status[%d] serv_desc[%s] size[%d]",
        status, serv_desc, *size));

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceDescription"));
    return status;
}

STATUS ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _in_ SOURCE_TYPE source_type,
        _in_ BOOLEAN find_nearest_serv, _out_ LOCATOR *serv_loc)
{
    STATUS status = ERROR;
    BOOLEAN ch_found = FALSE;
    NEAREST_DCA_SEARCH_INFO client_dca_search_enable_info = {0};
    SERVICE_CHANNEL_NUM nearest_chan_num = ILLEGAL_CHANNEL_NUMBER;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    SERVICE_CHANNEL_NUM actual_chan_num = 0;
#endif

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber"));

    if (NULL != serv_loc)
    {
        EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: "
            " chanNum[%d], find_nearest_serv[%u]", chan_num, find_nearest_serv));

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        switch (source_type)
        {
            case SOURCE_TYPE_FAV:
                if (TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(chan_num))
                {
                    status = FAVOURITES_GetActualChannelNumber(chan_num,&actual_chan_num, find_nearest_serv, &ch_found);
                    EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: chan[%d] actualChanNum[%d] status %d",
                        chan_num, actual_chan_num, status));
                    chan_num = actual_chan_num;
                    find_nearest_serv = FALSE;
                    if (status == OK)
                    {
                        status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num, serv_loc, find_nearest_serv);
                    }
                }
                else
                {
                    EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: Invalid Fav channel Number"));
                }
                break;

            case SOURCE_TYPE_ALL:
                CLIENT_GetNearestDCASearchInfo(&client_dca_search_enable_info);
                EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber boundary_check[%d], "
                    "find_nearest_serv = %u",client_dca_search_enable_info.boundary_check, find_nearest_serv));

                if((find_nearest_serv == TRUE) && (client_dca_search_enable_info.boundary_check == FALSE))
                {
                    status = SERVICEQUERY_FindNearestChannelNumber(client_dca_search_enable_info.boundary_check, chan_num, &nearest_chan_num);
                    EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: ALL: SERVICEQUERY_FindNearestChannelNumber: nearest_chan_num = %u",nearest_chan_num));
                    if(status == OK)
                    {
                        chan_num = nearest_chan_num ;
                    }
                    find_nearest_serv = FALSE;
                }
                if (TRUE == FAVOURITES_IsChannelNumberBelongsToFavourite(chan_num))
                {
                    status = FAVOURITES_GetActualChannelNumber(chan_num,&actual_chan_num, find_nearest_serv,&ch_found);
                    EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: chan[%d] actualChanNum[%d]",
                        chan_num, actual_chan_num));
                    chan_num = actual_chan_num;
                    find_nearest_serv = FALSE;
                }
                status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num, serv_loc, find_nearest_serv);
                break;

            case SOURCE_TYPE_BROADCASTER:
                status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num, serv_loc, find_nearest_serv);
                break;

            default:
                EPGE_ERROR_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: Invalid source type"));
        }
#else
        status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num, serv_loc, FALSE);
#endif
    }

    EPGE_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber: status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber"));
    return status;
}

STATUS ENGAPIDvbSimGetExtendedServiceInfo(_in_ LOCATOR *serv_loc,
    _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info)
{
    STATUS status = ERROR;
    USHORT provider_length = 0;
    USHORT name_length = ext_service_info->title_length;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetExtendedServiceInfo"));

    // Need to discuss whether double query is fine or need to introduce single

    status = ENGAPIDvbSimGetServiceName(serv_loc, ext_service_info->title, &name_length);
    EPGE_DBG(("ENGAPIDvbSimGetExtendedServiceInfo: ENGAPIDvbSimGetServiceName: "
        "status[%d] title[%s] length[%d]", status, ext_service_info->title, name_length));

    ext_service_info->title_length = name_length;

    ENGAPIDvbSimGetServiceProviderName(serv_loc,
                ext_service_info->provider, &provider_length);
    ext_service_info->provider_length = provider_length;
    EPGE_DBG(("ENGAPIDvbSimGetExtendedServiceInfo: "
        "ENGAPIDvbSimGetServiceProviderName: title[%s] length[%d]",
        ext_service_info->provider, ext_service_info->provider_length));

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetExtendedServiceInfo: status[%d]", status));
    return status;
}

STATUS ENGAPIDvbSimGetPrivateEPGInfoBits(_in_ LOCATOR *serv_locator,
        _in_ int descriptor_Tag, _out_ UBYTE *epg_info,
        _in_out_ USHORT *info_length)
{
    STATUS status = ERROR;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT installation_mode = INVALID_MODE;
#endif/*FEATURE_UNIFIED_PROFILE_SUPPORT*/

    if ((NULL == serv_locator) || (NULL == epg_info) || (NULL == info_length))
    {
        return status;
    }

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetPrivateEPGInfoBits"));
#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
        status = SetEPGInfoBitsForOTTIPService(serv_locator, epg_info, info_length);
#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/

    if (ERROR == status)
    {
        status = DBUTIL_GetPrivateEPGInfoBits(serv_locator, descriptor_Tag,
                    epg_info, info_length);
        EPGE_DBG(("ENGAPIDvbSimGetPrivateEPGInfoBits: "
                "DBUTIL_GetPrivateEPGInfoBits: status[%d] epg_info[%d] size[%d]",
                status, *epg_info, *info_length));
    }
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetPrivateEPGInfoBits"));
    return status;
}

STATUS ENGAPIDvbSimGetRecordReplayInfo(_in_ LOCATOR *serv_loc,
                                       _out_ UBYTE *rec_rep_info)
{
    STATUS status = ERROR;
    USHORT info_byte = RECORD_REPLAY_DESC_LEN;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetRecordReplayInfo"));

    if ((serv_loc != NULL) && (rec_rep_info != NULL))
    {
        status = DBUTIL_GetPrivateEPGInfoBits(serv_loc,
                        RECORD_REPLAY_DESC, rec_rep_info, &info_byte);
        EPGE_DBG(("ENGAPIDvbSimGetRecordReplayInfo: DBUTIL_GetPrivateEPGInfoBits: "
                    "status[%d] rec_rep_info[%d]", status, *rec_rep_info));
    }
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetRecordReplayInfo"));
    return status;
}

STATUS ENGAPIDvbSimGetGetRestartInfo(_in_ LOCATOR * serv_loc,
        _out_ RESTART_SERVICE_PROPERTY *restart_info)
{
    STATUS status = ERROR;
    UBYTE epg_info = 0;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetGetRestartInfo"));

    if((serv_loc != NULL) && (restart_info != NULL))
    {
        status = ENGAPIDvbSimGetRecordReplayInfo(serv_loc, &epg_info);
        if (status == OK)
        {
            restart_info->supported =
                ((epg_info & RESTART_AVAILABLE_MASK) == RESTART_AVAILABLE_MASK)
                    ? TRUE: FALSE;
        }
        status |= DBUTIL_GetRestartWindowDepth(serv_loc,&(restart_info->window_depth));
        EPGE_DBG(("ENGAPIDvbSimGetGetRestartInfo::supported[%d], depth[%d] and status[%d]",
            restart_info->supported,restart_info->window_depth,status));
    }
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetGetRestartInfo"));
    return status;
}

STATUS ENGAPIDvbSimGetTimeshiftAvailableInfo(_in_ LOCATOR * serv_loc,
        _out_ BOOLEAN *timeshift_available)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetTimeshifAvailableInfo"));

    if((serv_loc != NULL) && (timeshift_available != NULL))
    {
#ifndef ENABLE_TIMESHIFT_AVAILABILITY
        /* For projects that has EvoDB but not timeshiftAvailable configured in headend;
             * return value is TRUE. Once configuration is available in headend, above FD shall
             * be enabled.
             */
        *timeshift_available = TRUE;
        status = OK;
#else
        status = DBUTIL_GetTimeshiftAvailableInfo(serv_loc,timeshift_available);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("ENGAPIDvbSimGetTimeshiftAvailableInfo: status:%d",status));
        }
#endif
    }

    EPGE_DBG(("ENGAPIDvbSimGetTimeshifAvailableInfo::timeshift_available[0x%0X] status:%d",
                *timeshift_available,status));

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetTimeshifAvailableInfo"));
    return status;
}

/*
 * DVBSIM_CheckIfServRefIsInTable: given a service ref, & updates a boolean
 * value indicating whether or not the service ref is in the table.
 * If requested, will give the index (in the BAT service data array)
 * of the channel.
 */
STATUS DVBSIM_CheckIfServRefIsInTable(_in_ LOCATOR *service_loc,
        _out_ BOOLEAN *service_found, _out_ USHORT *service_index)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" DVBSIM_CheckIfServRefIsInTable "));

    status = DBUTIL_IsServicePresent(service_loc, service_found);
    EPGE_DBG(("DVBSIM_CheckIfServRefIsInTable: DBUTIL_IsServicePresent: "
            "status[%d] service_found[%d]", status, service_found));
    if (OK != status)
    {
        status = ERROR;
    }
    EPGE_EXIT_DBG((" DVBSIM_CheckIfServRefIsInTable "));
    return status;
}

USHORT ENGAPIDvbSimGetNumberOfServices(_in_ FRONTEND_TYPE front_end_type)
{
    STATUS status = ERROR;
    USHORT num_services = 0;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetNumberOfServices"));

    status = DBUTIL_GetNumServiceBasedOnFrontEnd(front_end_type, &num_services);

    EPGE_DBG(("ENGAPIDvbSimGetNumberOfServices"
        "DBUTIL_GetNumServiceBasedOnFrontEnd status[%d] num_services[%d]",
        status, num_services));

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetNumberOfServices"));
    return num_services;
}

STATUS ENGAPIDvbSimGetStreamCompType(_in_ LOCATOR *serv_locator, _out_ UBYTE *stream_content,_out_ UBYTE *component_type)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetStreamCompType"));
    status = DBUTIL_GetStreamCompType(serv_locator, stream_content, component_type);
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetStreamCompType"));

    return status;
}

#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
/* Method checks the deliver type of the service and if it's SERVICE_DELIVERY_TYPE_IP then
it sets the epg_info flag to "NON_RECORDABLE_MASK" */
static STATUS SetEPGInfoBitsForOTTIPService(_in_ LOCATOR *serv_locator,
    _out_ UBYTE *epg_info, _in_ USHORT *info_buffer_length)
{
    EPG_SERVICE_INFO serv_info = {{0}};
    STATUS status = ERROR;
#ifndef ENABLE_EMD_SUPPORT
    BOOLEAN ch_found = FALSE;
    USHORT serv_index = INVALID_INDEX;
#endif

#ifndef ENABLE_EMD_SUPPORT
    SDBM_API_IsServiceRefIsInDb(SDBMAdapter_GetHandle(), serv_locator, &ch_found, &serv_index, SDBM_BATDB);
    if (ch_found == TRUE)
    {
        DVBSIM_GetEPGServiceInfoAtIndex(serv_index, &serv_info);
        if (IS_IP_DELIVERY(serv_info.hybrid_serv_info.delivery_type))
        {
            /*Setting buffer length to MAX_NUM_EPG_INFO_BYTES*/
            *info_buffer_length = MAX_NUM_EPG_INFO_BYTES;

            /* Setting epg_info bit to NON_RECORDABLE_MASK, as the service
                is IP service and for IP service PVR functionality is not allowed. */
            epg_info[0] = epg_info[0] | NON_RECORDABLE_MASK;
            status = OK;
        }
        else
        {
            status = ERROR;
        }
    }
#else
    if (OK == SERVICEQUERY_GetEPGServiceInfo(FIND_TYPE_SERVICE_LOCATOR,
            serv_locator, NULL, FALSE, &serv_info) && (IS_IP_DELIVERY(serv_info.hybrid_serv_info.delivery_type))
            && (IS_IP_DELIVERY_SUB_TYPE_ABR(serv_info.hybrid_serv_info.delivery_sub_type)))
    {
        /*Setting buffer length to MAX_NUM_EPG_INFO_BYTES*/
        *info_buffer_length = MAX_NUM_EPG_INFO_BYTES;

        /* Setting epg_info bit to NON_RECORDABLE_MASK, as the service
        is IP service and for IP service PVR functionality is not allowed. */
        epg_info[0] = epg_info[0] | NON_RECORDABLE_MASK;
        status = OK;
     }
#endif
    return status;
}
#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/

