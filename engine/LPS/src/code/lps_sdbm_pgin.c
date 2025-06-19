/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_sdbm_pgin.c
 *  \brief LPS SDBM plug in.
 *
 *  Interface to LPS for accessing the SDBM APIs
 *
 *  $$Author: $
 *
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include "type.h"
#include "string.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apidbm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifndef ENABLE_EMD_SUPPORT
#include "sdbm.h"
#include "sdbm_common.h"
#include "lps_sdbm_pgin.h"
#endif
#include "lps_debug.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#define SDBM_CLIENT_NAME "LPS"

#ifndef MAX_NUM_EPG_INFO_BYTES
#define MAX_NUM_EPG_INFO_BYTES						(1)
#endif

#define MAX_NUM_DESCRIPTOR_INFO (255)
#define COMPONENT_DESCRIPTOR_TAG (0x50)

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
static SDBM_CLIENT_HANDLE f_sdbm_client_handle;

static void SDBMToLPSClbk(SDBM_CLIENT_HANDLE handle, ULONG event,
    void *payload);

static BOOLEAN IsOtherNetworkServicesSupported(void);

#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
/* Method checks the deliver type of the service and if it's SERVICE_DELIVERY_TYPE_IP then
it sets the epg_info flag to "NON_RECORDABLE_MASK" */
static STATUS SetEPGInfoBitsForOTTIPService(_in_ LOCATOR *serv_locator,
    _out_ UBYTE *epg_info, _in_ USHORT *info_buffer_length);
#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/

/*******************************************************************************
 *                        Internal Function Definition                         *
 ******************************************************************************/
/*
 * LPS to be added as a client with SDBM
 */
STATUS LPSSDBMPLUGIN_RegisterClient(void)
{
    STATUS status = ERROR;
    SDBM_CLIENT_PARAMS client_params = {{0}};

    client_params.callback = SDBMToLPSClbk;
    APIStrCpy(client_params.name, (const UBYTE*) SDBM_CLIENT_NAME) ;

    status = SDBM_API_RegisterClient(&client_params, &f_sdbm_client_handle);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSSDBMPLUGIN_RegisterClient:", "status[%d]", status));

    return status;
}

STATUS LPSSDBMPLUGIN_DeRegisterClient(void)
{
    STATUS status = ERROR;

    status = SDBM_API_DeRegisterClient(f_sdbm_client_handle);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSSDBMPLUGIN_DeRegisterClient:", "status[%d]", status));

    return status;
}

/*
 * Returns client handle for accessing SDBM.
 */
SDBM_CLIENT_HANDLE LPSSDBMPLUGIN_GetHandle(void)
{
    return f_sdbm_client_handle;
}

STATUS LPSSDBMPLUGIN_GetDVBServiceExtendedInfo(_in_ LOCATOR *serv_loc,
    _in_out_ EXTENDED_DVB_SERVICE_INFO *serv_info)
{
    XSTATUS status = XSTATUS_ERROR;
    LOCATOR serv_loc_other= {0};

    status = SDBM_API_GetDVBServiceExtendedInfoByLocator (LPSSDBMPLUGIN_GetHandle(),
        serv_info, serv_loc, SDBM_BATDB);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "getDVBServiceExtendedInfo: ",
        "SDBM_API_GetDVBServiceExtendedInfoByLocator() returned status [%d]", status));

    /*Required in case of error handling scenarios: if service locator does not contain cache type and index.*/
    if ((status != OK) && (OTHER_NETWORK_SERVICES_STORAGE_TYPE_NONE !=
        CLIENT_GetOtherNetworkServicesStorage()))
    {
        /* Update the locator with proper cache-type, for calling ONSIM module functions. */
        memcpy(&serv_loc_other, serv_loc, sizeof(LOCATOR));
        serv_loc_other.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;

        status = SDBM_API_GetDVBServiceExtendedInfoByLocator (LPSSDBMPLUGIN_GetHandle(),
            serv_info, serv_loc, SDBM_ONSDB);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "getDVBServiceExtendedInfo: ",
            "SDBM_API_GetDVBServiceExtendedInfoByLocator() returned status [%d]", status));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "getDVBServiceExtendedInfo: ",
        "returned with status [%d]", status));
    return status;
}

/* This function is usefull in the frequent data acessing of the service */
STATUS LPSSDBMPLUGIN_GetDVBServiceInfo(_in_ LOCATOR *serv_loc,
    _in_out_ DVB_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    BOOLEAN is_sdt_info_available = FALSE;
    LOCATOR serv_loc_other = {0};
    ONS_SERVICE_INFO ons_svc_info = {{{0}}};
    EPG_SERVICE_INFO *epg_svc_info = NULL;

    if(serv_loc != NULL && serv_info != NULL)
    {
        status = SDBM_API_GetDvbServiceInfoByLocator (serv_info, serv_loc, &is_sdt_info_available, SDBM_BATDB);

        /*Required in case of error handling scenarios: if service locator does
        not contain cache type and index.*/
        /*ULive00988400-if APIServiceInfo() returns error then engine will get service info from ONS Cache*/

        if (((OK != status) || (FALSE == is_sdt_info_available)) &&
            ((TRUE == CLIENT_IsBATServicesSubsetOfOtherNetwork()) ||
             (serv_loc->extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_STORED))
            )
        {
            epg_svc_info = &ons_svc_info.epg_svc_info;

            memcpy(&serv_loc_other, serv_loc, sizeof(LOCATOR));
            serv_loc_other.extra_info.cache_info.cache_type
                = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
            SDBM_API_GetONSInfoFromLocator(LPSSDBMPLUGIN_GetHandle(), &serv_loc_other, &ons_svc_info);
            serv_info->serv_type = epg_svc_info->serv_type;
            serv_info->serv_ref = epg_svc_info->serv_locator.loc.srv_ref;
            serv_info->serv_info = epg_svc_info->serv_info;

            memcpy(&serv_info->service_genre, &ons_svc_info.epg_svc_info.service_genre, sizeof(DVB_SERVICE_GENRE_INFO));
            serv_info->record_replay_info = ons_svc_info.xtv_record_replay_info;

            SDBM_API_GetPseudoChannelNumberAtSlotIndex(LPSSDBMPLUGIN_GetHandle(),
                    (USHORT)(serv_loc->extra_info.cache_info.cache_index), &serv_info->pseudo_ch, SDBM_ONSDB);
        }
    }

    return status;
}

STATUS LPSSDBMPLUGIN_GetServiceLocatorFromActualChannelNumber(
    _in_ SERVICE_CHANNEL_NUM chan_num, _out_ LOCATOR *serv_loc, _in_ BOOLEAN find_nearest_serv)
{
    STATUS status = ERROR;
    USHORT slot_num = INVALID_ONS_SERVICE_INDEX;
    BOOLEAN belongs_to_ons = FALSE;
    BOOLEAN ch_found = FALSE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSSDBMPLUGIN_GetServiceLocatorFromActualChannelNumber ",
        "chanNum[%d]", chan_num));

    SDBM_API_GetStatusOfPCNBelongsToONS(LPSSDBMPLUGIN_GetHandle(), chan_num,
            &belongs_to_ons);

    if (NULL != serv_loc)
    {
        if ((TRUE == CLIENT_IsBATServicesSubsetOfOtherNetwork()) ||
            (TRUE == belongs_to_ons))
        {
            status = SDBM_API_GetSlotIndexFromChannelNumber(LPSSDBMPLUGIN_GetHandle(),
                chan_num, find_nearest_serv, &slot_num, SDBM_ONSDB);

            if ((OK == status) && (INVALID_ONS_SERVICE_INDEX != slot_num))
            {
                status = SDBM_API_GetLocatorByIndex(LPSSDBMPLUGIN_GetHandle(),
                            serv_loc, slot_num, SDBM_ONSDB);
            }

            if (OK != status)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPSSDBMPLUGIN_GetServiceLocatorFromActualChannelNumber",
                    "failed to get stored other network service info"));
            }
        }
        else
        {
            status = SDBM_API_CheckIfPseudoChIsInDb(LPSSDBMPLUGIN_GetHandle(), chan_num,
                         &ch_found, &slot_num, find_nearest_serv, SDBM_BATDB);

            if ((OK == status) && (TRUE == ch_found))
            {
                status = SDBM_API_GetLocatorByIndex(LPSSDBMPLUGIN_GetHandle(), serv_loc,
                    slot_num, SDBM_BATDB);
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        " LPSSDBMPLUGIN_GetServiceLocatorFromActualChannelNumber:",
        " status = %d", status));

    return status;
}

/* Get the service name from the service locator */
STATUS LPSSDBMPLUGIN_GetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name,
    _in_out_ USHORT *size)
{
    STATUS status = ERROR;
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
    EXTENDED_DVB_SERVICE_INFO ext_serv_info = {0} ;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSDBMPLUGIN_GetServiceName ", "called"));

    if((serv_loc != NULL) && (serv_name != NULL) && (size != NULL))
    {
        ext_serv_info.title = srv_title;
        ext_serv_info.title_length = MAX_DVB_TITLE;

        status = LPSSDBMPLUGIN_GetDVBServiceExtendedInfo(serv_loc, &ext_serv_info);
        if(status == OK)
        {
            if(*size > ext_serv_info.title_length)
            {
                *size = ext_serv_info.title_length;
            }

            APIStrnCpy(serv_name, ext_serv_info.title, *size);
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSSDBMPLUGIN_GetServiceName",
                "NOTICE:getDVBServiceExtendedInfo Failed"));
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSSDBMPLUGIN_GetServiceName :", " status = %d", status));

    return status;
}

STATUS LPSSDBMPLUGIN_GetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc,
        _out_ EPG_SERVICE_INFO *serv_info)
{
    return SDBM_API_GetEPGServiceInfoFromServiceLocator(
                LPSSDBMPLUGIN_GetHandle(), serv_loc, serv_info);
}

BOOLEAN LPSSDBMPLUGIN_IsServiceAvailable(_in_out_ LOCATOR *serv_loc)
{
    BOOLEAN service_found = FALSE;
    USHORT service_index = 0;

    /* Change it once we are able to get the locator */
    serv_loc->extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
    SDBM_API_IsServiceRefIsInDb(LPSSDBMPLUGIN_GetHandle(), serv_loc,
        &service_found, &service_index, SDBM_ONSDB);

    if (TRUE == service_found)
    {
        SDBM_API_GetServiceAvailablityBySlot(LPSSDBMPLUGIN_GetHandle(),
            service_index, &service_found, SDBM_ONSDB);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XCtlgGetServiceLocatorFromXtvLocator",": <service_not_available>"));
    }
    else
    {
        serv_loc->extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_SI;
        SDBM_API_IsServiceRefIsInDb(LPSSDBMPLUGIN_GetHandle(), serv_loc,
            &service_found, &service_index, SDBM_BATDB);
    }
    return service_found;
}

ULONG LPSSDBMPLUGIN_GetServTypeMaskFromServType(SERVICE_TYPE service_type)
{
    return SDBM_API_ServTypeMaskFromServType(service_type);
}

void LPSSDBMPLUGIN_GetSITableLoadStatus(TABLE_TYPE table_id, BOOLEAN *load_status)
{
    ULONG si_table_id = 0;

    if (BAT == table_id)
    {
        si_table_id = SDBM_SI_TABLE_INDEX_BAT;
    }
    else if (NIT == table_id)
    {
        si_table_id = SDBM_SI_TABLE_INDEX_NIT;
    }

    SDBM_API_GetSITableLoadStatus(si_table_id, load_status);
}

STATUS LPSSDBMPLUGIN_GetPrivateEPGInfoBits(_in_ LOCATOR *serv_locator,
    _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *info_buffer_length)
{
    STATUS status = ERROR;
    DESC_INPUT_DATA desc_input = {0};
    TABLE_TYPE table_id = SDT;
    LOCATOR loc = {0};
    ONS_SERVICE_INFO ons_svc_info = {{{0}}};

    if ((serv_locator != NULL) && (epg_info != NULL) && (info_buffer_length != NULL))
    {
#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
        status = SetEPGInfoBitsForOTTIPService(serv_locator, epg_info, info_buffer_length);
#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/
        if (status == ERROR)
        {
            desc_input.type.service_ref = &(serv_locator->loc.srv_ref);
            desc_input.tag = (UBYTE)(serv_locator->loc_type);
            status = APIGetDescriptor(descriptor_Tag, table_id, (USHORT)PRIV_DESCRIPTOR,
                desc_input, epg_info, info_buffer_length);

            if ((OK != status) && (descriptor_Tag == RECORD_REPLAY_DESC) &&
                (TRUE == IsOtherNetworkServicesSupported()))
            {
                /*Read Service RecordReplayAccessInfo info from ONS*/
                loc=*serv_locator;
                loc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
                SDBM_API_GetONSInfoFromLocator(LPSSDBMPLUGIN_GetHandle(), &loc, &ons_svc_info);

                if(OK == status)
                {
                    *epg_info = ons_svc_info.xtv_record_replay_info;
                }
            }
        }
    }

    return status;
}

BOOLEAN LPSSDBMPLUGIN_IsServiceInViewerBouqet(_in_ LOCATOR *service_locator)
{
    BOOLEAN service_found = FALSE;
    USHORT service_index = 0;

    SDBM_API_IsServiceRefIsInDb(LPSSDBMPLUGIN_GetHandle(), service_locator,
                &service_found, &service_index, SDBM_BATDB);

    return service_found;
}

/*******************************************************************************
 *                  Local Function Definitions                                 *
 ******************************************************************************/
static void SDBMToLPSClbk(SDBM_CLIENT_HANDLE handle, ULONG event,
    void *payload)
{
/*
 * LPS not interested any notifiactions from SDBM.
 */
}

/** This function return true if the third party services are Supported .
    Otherwise returns false */
static BOOLEAN IsOtherNetworkServicesSupported(void)
{
    BOOLEAN is_supported = FALSE;
    UBYTE purchase_mode = 0;
    STATUS status = ERROR;

    if(OTHER_NETWORK_SERVICES_STORAGE_TYPE_NONE ==
        CLIENT_GetOtherNetworkServicesStorage())
    {
        is_supported = FALSE;
    }
    else
    {
        status = STORAGE_API_GetBoxPurchaseMode(&purchase_mode);
        /* 1)If there is Valid Storage Type defined and box purchase mode is not defined. OR,
           2)If box purchase mode is defined, then box mode should be Third party mode,
                then only we arrive at a decision that project supports Other Network Service.*/
        if ((status == ERROR) || ((status == OK) && (purchase_mode == THIRD_PARTY_PURCHASE_MODE)))
        {
            is_supported = TRUE;
        }
    }

    return is_supported;
}

#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
/* Method checks the deliver type of the service and if it's SERVICE_DELIVERY_TYPE_IP then
it sets the epg_info flag to "NON_RECORDABLE_MASK" */
static STATUS SetEPGInfoBitsForOTTIPService(_in_ LOCATOR *serv_locator,
    _out_ UBYTE *epg_info, _in_ USHORT *info_buffer_length)
{
    STATUS status = ERROR;
    BOOLEAN ch_found = FALSE;
    USHORT serv_index = INVALID_INDEX;
    EPG_SERVICE_INFO serv_info = {{0}};

    SDBM_API_IsServiceRefIsInDb(LPSSDBMPLUGIN_GetHandle(), serv_locator, &ch_found,
        &serv_index, SDBM_BATDB);

    if (ch_found == TRUE)
    {
        SDBM_API_GetEPGServiceInfoByIndex(LPSSDBMPLUGIN_GetHandle(),
                        &serv_info, serv_index, SDBM_BATDB);

        if (serv_info.hybrid_serv_info.delivery_type == SERVICE_DELIVERY_TYPE_IP)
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
    return status;
}
#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/

/*Method to get the component_type*/
STATUS LPSSDBMPLUGIN_GetStreamCompType(_in_ LOCATOR *serv_locator, _out_ UBYTE *stream_content,_out_ UBYTE *component_type)
{
    STATUS status = ERROR;
    DESC_INPUT_DATA desc_input = {0};
    TABLE_TYPE table_id = SDT;
    int descriptor_Tag = COMPONENT_DESCRIPTOR_TAG;
    UBYTE desc_info[MAX_NUM_DESCRIPTOR_INFO] = {0};
    USHORT info_buffer_length = MAX_NUM_DESCRIPTOR_INFO;

    if ((serv_locator != NULL))
    {
        desc_input.type.service_ref = &(serv_locator->loc.srv_ref);
        desc_input.tag = (UBYTE)(serv_locator->loc_type);
        status = APIGetDescriptor(descriptor_Tag, table_id, 0, desc_input, desc_info, &info_buffer_length);
        if(OK == status)
        {
            if(stream_content != NULL)
            {
                *stream_content = (desc_info[0]&(0x0F));
            }
            if(component_type != NULL)
            {
                *component_type= desc_info[1];
            }
        }
    }
    return status;
}


