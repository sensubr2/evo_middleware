/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_dvbeim.c
 *  \brief DVB Event information module
 *
 *  This module is responsible for providing dvb eit informaions to internal lps
 *  modules
 *
 *  \see lps_dvbeim.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <time.h>
#include "string.h"

/* API includes */
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xsignup.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicdb.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "apirtc.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* NVRAM */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_util.h"

#include "lps_util.h"
#include "lps_dvbeim.h"
#include "lps_service.h"
#include "lps_config.h"
#include "lps_debug.h"


/*******************************************************************************
 *                  Public Function Definitions                                *
 *******************************************************************************/

/* Retrieve the Event information from core */
STATUS LPSDVBEIM_GetEPGInfoBits(_in_ LOCATOR *event_locator, _in_ UBYTE num_bytes,
    _out_ UBYTE* epg_info)
{
    STATUS status = ERROR;

    status = ENGAPIDvbEimGetEPGInfoBits(event_locator, num_bytes, epg_info);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDVBEIM_GetEPGInfoBits: ",
        "Return status %d",status));
    return status;
}

STATUS LPSDVBEIM_GetExtendedEventInfo(_in_ LOCATOR *evt_loc,
    _out_ EXTENDED_EVENT_INFO *sch_event_extended_info)
{
    STATUS status = ERROR;

    status = DVBEIM_GetExtendedEventInfo(evt_loc, sch_event_extended_info);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDVBEIM_GetExtendedEventInfo: ",
        "Return status %d",status));
    return status;
}

#ifdef ENABLE_IBSI_SUPPORT
/* Retrieve the Event information from ibsi db */
STATUS LPSDVBEIM_GetIBSIEventInfo(_in_ LOCATOR *evt_loc, _out_ DVB_EVENT_IBSI_BOOKING_INFO *event_info)
{
    STATUS status = ERROR;

    if((event_info != NULL) && (evt_loc != NULL) && (evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT))
    {
        status = DVBEIM_GetEventInfoByEventLocator(evt_loc, event_info);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDVBEIM_GetEventInfo: ",
        "Return status %d",status));
    return status;
}
#endif

/* Retrieve the Event information from core */
STATUS LPSDVBEIM_GetEventInfo(_in_ LOCATOR *evt_loc, _out_ LPS_BOOKABLE_EVENT_INFO *sch_event_info, _in_ UBYTE max_size)
{
    STATUS status = ERROR;

	if((sch_event_info != NULL) && (evt_loc != NULL) && (evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT))
	{
		status = DVBEIM_GetSchGridEventInfo(evt_loc, &sch_event_info->evt_grid_item);
	}

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDVBEIM_GetEventInfo: ",
        "Return status %d",status));
    return status;
}

/* Retrieve the Event name */
STATUS LPSDVBEIM_GetEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_name, _in_out_ USHORT *size)
{
    STATUS status = ERROR;

    status = ENGAPIDvbEimGetEventName(evt_loc, evt_name, size);

    return status;
}

/* Retrieve the Content ID of the event */
STATUS LPSDVBEIM_GetContentID(_in_ LOCATOR *evt_loc, _out_ UBYTE *contentID, _in_out_ USHORT *size)
{
    STATUS status = ERROR;

    status = ENGAPIDvbEimGetContentID(evt_loc, contentID, size);

    return status;
}

/* Retrieve the Instance ID of the event */
STATUS LPSDVBEIM_GetInstanceID(_in_ LOCATOR *evt_loc, _out_ UBYTE *contentID, _in_out_ USHORT *size)
{
    STATUS status = ERROR;

    status = ENGAPIDvbEimGetInstanceID(evt_loc, contentID, size);

    return status;
}



STATUS LPSDVBEIM_GetCRIDInfoFromEvent(_in_ LOCATOR *evt_loc, _out_ CRID_INFO *crid_info)
{
    STATUS status = ERROR;

    status = DVBEIM_GetCRIDInfoFromEvent(evt_loc, crid_info);

    return status;
}

STATUS LPSDVBEIM_GetSeriesExtendedInfo(GROUP_INFO *group_info)
{
    STATUS  status = ERROR;

    if(group_info != NULL && group_info->group_id != NULL)
    {
        status = DVBEIM_GetSeriesExtendedInfoFromDB(group_info);
    }

    return status;
}

STATUS LPSDVBEIM_GetSeriesInfo(_in_ LOCATOR *evt_loc,_out_ BOOLEAN *is_series,
                            _out_ USHORT *series_id)
{
    STATUS status = ERROR;

    status = DVBEIM_GetSeriesInfo(evt_loc, is_series, series_id);

    return status;
}

/*Function to get DVB Event Refference from DVB Service Refference */
STATUS LPSDVBEIM_GetEventRefFromServiceRef(_in_ SERVICE_REF *service_ref,
    _out_ DVB_EVENT_REF *event_ref )
{
    STATUS              status      =   OK;

    event_ref->service_id               = service_ref->service_id;
    event_ref->original_network_id      = service_ref->original_network_id;
    event_ref->transport_stream_id      = service_ref->transport_stream_id;
    event_ref->event_id                 = 0;
    return status;
}

#ifdef FEATURE_EXT_EVENT_INFO
STATUS LPSDVBEIM_GetExtendedEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE **ext_event_desc,
    _in_out_ USHORT *size, _in_ ULONG evt_start_time)
{
    STATUS  status  = ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPSDVBEIM_GetExtendedEventDescription", "Entry"));

    status = ENGAPIDvbEimGetExtendedEventDescription(evt_loc, ext_event_desc, size, evt_start_time);

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPSDVBEIM_GetExtendedEventDescription:",
        " status = %d",status));

    return status;
}

#endif /*FEATURE_EXT_EVENT_INFO*/

