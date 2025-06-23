/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_service.c
 *  \brief LPS service of providing service information
 *
 *  This module is responsible for handling signup events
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
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

#ifdef ENABLE_EMD_SUPPORT
#include "lps_emd_pgin.h"
#else
#include "sdbm.h"
#include "sdbm_common.h"
#include "lps_sdbm_pgin.h"
#endif /* ENABLE_EMD_SUPPORT */

#include "lps_service.h"
#include "lps_debug.h"

/*******************************************************************************
 *                        Internal Function Definition                         *
 ******************************************************************************/
STATUS LPSSERVICE_GetDVBServiceExtendedInfo(_in_ LOCATOR *serv_loc,
        _in_out_ EXTENDED_DVB_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

#ifdef ENABLE_EMD_SUPPORT
    status = LPSEMDPLUGIN_GetDVBServiceExtendedInfo(serv_loc, serv_info);
#else
    status = LPSSDBMPLUGIN_GetDVBServiceExtendedInfo(serv_loc, serv_info);
#endif /* ENABLE_EMD_SUPPORT */

    return status;
}

STATUS LPSSERVICE_GetServiceLocatorFromActualChannelNumber(
        _in_ SERVICE_CHANNEL_NUM chan_num, _out_ LOCATOR *serv_loc,
        _in_ BOOLEAN find_nearest_serv)
{
    STATUS status = ERROR;

#ifdef ENABLE_EMD_SUPPORT
    status = LPSEMDPLUGIN_GetServiceLocatorFromActualChannelNumber(chan_num,
                serv_loc, find_nearest_serv);
#else
    status = LPSSDBMPLUGIN_GetServiceLocatorFromActualChannelNumber(chan_num,
                serv_loc, find_nearest_serv);
#endif /* ENABLE_EMD_SUPPORT */

    return status;
}

STATUS LPSSERVICE_GetServiceName(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_name, _in_out_ USHORT *size)
{
    STATUS status = ERROR;

#ifdef ENABLE_EMD_SUPPORT
    status = LPSEMDPLUGIN_GetServiceName(serv_loc, serv_name, size);
#else
    status = LPSSDBMPLUGIN_GetServiceName(serv_loc, serv_name, size);
#endif /* ENABLE_EMD_SUPPORT */

    return status;
}

STATUS LPSSERVICE_GetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *serv_loc,
        _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;

#ifdef ENABLE_EMD_SUPPORT
    status = LPSEMDPLUGIN_GetEPGServiceInfoFromServiceLocator(serv_loc,
                serv_info);
#else
    status = LPSSDBMPLUGIN_GetEPGServiceInfoFromServiceLocator(serv_loc,
                serv_info);
#endif /* ENABLE_EMD_SUPPORT */

    return status;
}

BOOLEAN LPSSERVICE_IsServiceAvailable(_in_ LOCATOR *serv_loc)
{
    BOOLEAN service_found = FALSE;

#ifdef ENABLE_EMD_SUPPORT
    service_found = LPSEMDPLUGIN_IsServiceAvailable(serv_loc);
#else
    service_found = LPSSDBMPLUGIN_IsServiceAvailable(serv_loc);
#endif /* ENABLE_EMD_SUPPORT */

    return service_found;
}

ULONG LPSSERVICE_GetServTypeMaskFromServType(SERVICE_TYPE service_type)
{
#ifdef ENABLE_EMD_SUPPORT
    return LPSEMDPLUGIN_GetServTypeMaskFromServType(service_type);
#else
    return LPSSDBMPLUGIN_GetServTypeMaskFromServType(service_type);
#endif /* ENABLE_EMD_SUPPORT */
}

ULONG LPSSERVICE_GetServTypeFromMask(ULONG service_type_mask)
{
#ifdef ENABLE_EMD_SUPPORT
    return LPSEMDPLUGIN_GetServTypeFromMask(service_type_mask);
#else
    return 0;
#endif /* ENABLE_EMD_SUPPORT */
}

void LPSSERVICE_GetSITableLoadStatus(TABLE_TYPE table_id, BOOLEAN *load_status)
{
#ifdef ENABLE_EMD_SUPPORT
    LPSEMDPLUGIN_GetSITableLoadStatus(table_id, load_status);
#else
    LPSSDBMPLUGIN_GetSITableLoadStatus(table_id, load_status);
#endif
}

STATUS LPSSERVICE_GetPrivateEPGInfoBits(_in_ LOCATOR *serv_locator,
    _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *info_buffer_length)
{
#ifdef ENABLE_EMD_SUPPORT
    return LPSEMDPLUGIN_GetPrivateEPGInfoBits(serv_locator, descriptor_Tag, epg_info,
        info_buffer_length);
#else
    return LPSSDBMPLUGIN_GetPrivateEPGInfoBits(serv_locator, descriptor_Tag, epg_info,
        info_buffer_length);
#endif
}

STATUS LPSSERVICE_GetDVBServiceInfo(_in_ LOCATOR *serv_loc,
    _in_out_ DVB_SERVICE_INFO *serv_info)
{
#ifdef ENABLE_EMD_SUPPORT
        return LPSEMDPLUGIN_GetDVBServiceInfo(serv_loc, serv_info);
#else
        return LPSSDBMPLUGIN_GetDVBServiceInfo(serv_loc, serv_info);
#endif
}

BOOLEAN LPSSERVICE_IsServiceInViewerBouqet(_in_ LOCATOR *service_locator)
{
#ifdef ENABLE_EMD_SUPPORT
        return LPSEMDPLUGIN_IsServiceInViewerBouqet(service_locator);
#else
        return LPSSDBMPLUGIN_IsServiceInViewerBouqet(service_locator);
#endif
}

STATUS LPSSERVICE_GetStreamCompType(_in_ LOCATOR *serv_locator, _out_ UBYTE *stream_content,_out_ UBYTE *component_type)
{
#ifdef ENABLE_EMD_SUPPORT
        return LPSEMDPLUGIN_GetStreamCompType(serv_locator,stream_content,component_type);
#else
        return LPSSDBMPLUGIN_GetStreamCompType(serv_locator,stream_content,component_type);
#endif
}

