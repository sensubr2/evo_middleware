/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_emd_pgin.c
 *  \brief LPS EMD Plug in
 *
 *  Interface to LPS for accessing the EMD APIs
 *
 *  \see lps_service.h
 *
 *  $$Author: $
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
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "system_common.h"

#include "dp_api.h"
#include "db_client_api.h"
#include "service_api.h"

#include "lps_emd_pgin.h"
#include "lps_debug.h"

STATUS LPSEMDPLUGIN_GetDVBServiceExtendedInfo(_in_ LOCATOR *serv_loc,
        _in_out_ EXTENDED_DVB_SERVICE_INFO *serv_info)
{
    return ENGAPIDvbSimGetExtendedServiceInfo(serv_loc, serv_info);
}

STATUS LPSEMDPLUGIN_GetServiceLocatorFromActualChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _out_ LOCATOR *serv_loc,
        _in_ BOOLEAN find_nearest_serv)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info = {{0}};

    status = ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber(chan_num,
        0, find_nearest_serv, &serv_info);
    if (OK == status)
    {
        *serv_loc = serv_info.serv_locator;
    }
    return status;
}

STATUS LPSEMDPLUGIN_GetServiceName(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_name, _in_out_ USHORT *size)
{
    return ENGAPIDvbSimGetServiceName(serv_loc, serv_name, size);
}

STATUS LPSEMDPLUGIN_GetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc,
        _out_ EPG_SERVICE_INFO *serv_info)
{
    return ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(
                serv_loc, serv_info);
}

BOOLEAN LPSEMDPLUGIN_IsServiceAvailable(_in_out_ LOCATOR *serv_loc)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info = {{0}};
    BOOLEAN service_found = FALSE;

    status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(serv_loc,
                &serv_info);
    if (OK == status)
    {
        service_found = TRUE;
    }
    return service_found;
}

ULONG LPSEMDPLUGIN_GetServTypeMaskFromServType(SERVICE_TYPE service_type)
{
    return DBS_API_GetServTypeMaskFromServType(service_type);
}

ULONG LPSEMDPLUGIN_GetServTypeFromMask(ULONG service_type_mask)
{
    return DBS_API_GetServiceTypeFromMask(service_type_mask);
}

void LPSEMDPLUGIN_GetSITableLoadStatus(TABLE_TYPE table_id, BOOLEAN *load_status)
{
    DBS_API_GetSITableLoadStatus(table_id, load_status);
}

STATUS LPSEMDPLUGIN_GetPrivateEPGInfoBits(_in_ LOCATOR *serv_locator,
    _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *info_buffer_length)
{
    return ENGAPIDvbSimGetPrivateEPGInfoBits(serv_locator, descriptor_Tag, epg_info,
        info_buffer_length);
}

STATUS LPSEMDPLUGIN_GetDVBServiceInfo(_in_ LOCATOR *serv_loc,
    _in_out_ DVB_SERVICE_INFO *serv_info)
{
    return ENGAPIDvbSimGetServiceInfo(serv_loc, serv_info);
}

BOOLEAN LPSEMDPLUGIN_IsServiceInViewerBouqet(_in_ LOCATOR *service_locator)
{
    BOOLEAN service_found = FALSE;
    USHORT service_index = 0;

    /* With EMD support, service_index will not be filled */
    DVBSIM_CheckIfServRefIsInTable(service_locator, &service_found, &service_index);

    return service_found;
}

STATUS LPSEMDPLUGIN_GetStreamCompType(_in_ LOCATOR *serv_locator, _out_ UBYTE *stream_content,_out_ UBYTE *component_type)
{
    return ENGAPIDvbSimGetStreamCompType(serv_locator, stream_content, component_type);
}

