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
*  Task/Module Name    :  XTV Application XTV PVR Event module                *
*  File Name           :  xtveimserver.c                                            *
*  Author              :  Leon Mu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV PVR Event                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.30.1.15  $$Author:   satisha  $$Date:   Aug 13 2007 14:26:02  $ *
*                                                                             *
******************************************************************************/

#include <time.h>
#include "string.h"
#include "type.h"
#include "device.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "memman_api.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apiprov.h"
#include "apimodem.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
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


/* AppEngine specific headers */
#include "cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "corestubs.h"
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "onsim.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "xtvmanrec.h"
#include "system.h"
#include "stream.h"
#include "xtvappinit.h"
#include "hephistoryparser.h"
#include "profile.h"
#include "streamstate.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

#include "appengrpc.h"
#include "xtveimserver.h"

#ifdef _DEBUG
#define EPGE_DBG(x)
#define EPGE_ERROR_DBG(x)
#else
#define EPGE_DBG(x)
#define EPGE_ERROR_DBG(x)
#endif

#define MAX_SIM_BUFFER      (255)

static void DeSerializeBookEventParam(_in_ UBYTE *shm,
                                      _in_ XTV_BOOKABLE_EVENT *bookable_event,
                                      _in_ XTV_EVENT_BOOKING_OPTION *booking_option);

SYSTEM_STATUS ENGAPIXtvEimGetXTVEventSchedulerEventLocator_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    XSTATUS api_status = XSTATUS_ERROR;
    LOCATOR xtv_loc = {0};
    LOCATOR dvb_evt_loc = {0};

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_loc.loc_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_loc.origin_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_loc.loc.xtv_prog_id);

    api_status = ENGAPIXtvEimGetXTVEventSchedulerEventLocator(&xtv_loc, &dvb_evt_loc);
    EPGE_DBG(("ENGAPIXtvEimGetXTVEventSchedulerEventLocator_Stub: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(DVB_EVENT_REF);

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    if (XSTATUS_OK == api_status)
    {
        status |= IPCUtil_SerializeUint16(msg, dvb_evt_loc.loc.evt_ref.event_id);
        status |= IPCUtil_SerializeUint16(msg, dvb_evt_loc.loc.evt_ref.service_id);
        status |= IPCUtil_SerializeUint16(msg, dvb_evt_loc.loc.evt_ref.transport_stream_id);
        status |= IPCUtil_SerializeUint16(msg, dvb_evt_loc.loc.evt_ref.original_network_id);
    }
    return status;
}

SYSTEM_STATUS ENGAPIXtvEimBookEvent_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    XSTATUS api_status = XSTATUS_ERROR;
    XTV_BOOKABLE_EVENT bookable_event = {{0}};
    XTV_EVENT_BOOKING_OPTION booking_option = {0};
    LOCATOR booked_xtv_evt_loc = {0};
    XTV_BOOKING_STATUS booking_state = XTV_BOOKING_STATUS_NONE;
    XTV_BOOKING_TYPE old_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN] = {0};
    UBYTE synopsis[SYNOPSIS_MAX_SIZE + PREFIX_AND_TER_LEN] = {0};
    UBYTE serv_provider[MAX_SIM_BUFFER + 1]   = {0};
    UBYTE private_data_byte[MAX_SIM_BUFFER]   = {0};
    const uint8_t *arg  = pl;
    UBYTE *shm_data     = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    UBYTE additional_info = 0;
    ULONG unique_key    = 0;
    CRID_INFO event_crid_info = {0};

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&unique_key);
    arg = IPCUtil_DeserializeUint32(arg, &msg_len);

    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_XTV_EIM_BOOK_EVENT, (unsigned int)unique_key);
    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory(shm_key, msg_len);

    EPGE_DBG(("Out::msg_len[%d] shm_data[0x%x]", msg_len, shm_data));

    bookable_event.ext_service_info.title = srv_title;
    bookable_event.ext_service_info.provider = serv_provider;

    if (shm_data != NULL)
    {
        memcpy(&bookable_event.event_loc, shm_data, sizeof(LOCATOR));
        shm_data += sizeof(LOCATOR);

        if(bookable_event.event_loc.loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
            /* GRID_EVENT_INFO */
            bookable_event.event_info.evt_grid.event_crid_info = &event_crid_info;
            bookable_event.event_info.evt_grid.private_data_byte = private_data_byte;
            bookable_event.event_info.evt_grid.additional_info = &additional_info;
    bookable_event.event_info.evt_grid.event_title = event_title;
    bookable_event.event_info.evt_grid.synopsis= synopsis;
        }
        else if(bookable_event.event_loc.loc_type != LOCATOR_TYPE_DVB_TS_EVENT)
        {
            msg_len += IPCUtil_SizeofUint32() * 2;
            IPCUtil_AllocateMessage(msg, msg_len, 0);
            status = IPCUtil_SerializeUint32(msg, XSTATUS_ERROR);
            status = IPCUtil_SerializeUint32(msg, XTV_BOOKING_STATUS_NONE);
            APPENGRPC_UnmapSharedMemory(shm_key);
            return status;
        }

        DeSerializeBookEventParam(shm_data, &bookable_event, &booking_option);
        EPGE_DBG(("ENGAPIXtvEimBookEvent_Stub(): [%d, %d, %d, %d, %d, %d, %d, %d]",
            bookable_event.event_loc.loc_type, bookable_event.event_loc.origin_type, bookable_event.event_loc.loc.evt_ref.event_id,
            bookable_event.event_loc.loc.evt_ref.service_id, bookable_event.event_loc.loc.evt_ref.transport_stream_id,
            bookable_event.event_loc.loc.evt_ref.original_network_id, booking_option.event_booking_priority, booking_option.event_booking_type));

    api_status = ENGAPIXtvEimBookEvent(&bookable_event, &booking_option, &booked_xtv_evt_loc, &booking_state, &old_booking_type);
    EPGE_DBG(("ENGAPIXtvEimBookEvent_Stub: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
        msg_len += sizeof(LOCATOR);
        msg_len += IPCUtil_SizeofInt32();
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    if (XSTATUS_OK == api_status)
    {
            status |= IPCUtil_SerializeData(msg, (uint8_t *)&booked_xtv_evt_loc, sizeof(LOCATOR));
            status |= IPCUtil_SerializeInt32(msg, booking_state);
        status |= IPCUtil_SerializeUint32(msg, old_booking_type);
        EPGE_DBG(("ENGAPIXtvEimBookEvent_Stub: booked_Xtv_evt_loc[%d, %d, %d], booking_state[%d]",
            booked_xtv_evt_loc.loc_type, booked_xtv_evt_loc.origin_type, booked_xtv_evt_loc.loc.xtv_prog_id, booking_state));
    }
        else
        {
            status |= IPCUtil_SerializeInt32(msg, booking_state);
        }

        APPENGRPC_UnmapSharedMemory(shm_key);
    }

    return status;
}

SYSTEM_STATUS ENGAPIXtvEimCommitBookedEvent_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    XSTATUS api_status = XSTATUS_ERROR;
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XTV_BOOKING_STATUS xtv_booking_strategy = XTV_BOOKING_STATUS_NONE;
    LOCATOR booked_xtv_event_loc = {0};
    XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option = XTV_EVENT_BOOKING_COMMIT_OPTION_NONE;
    XTV_BOOKING_TYPE original_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &xtv_booking_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_booking_strategy);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&booked_xtv_event_loc.loc_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&booked_xtv_event_loc.origin_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&booked_xtv_event_loc.loc.xtv_prog_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &booking_commit_option);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &original_booking_type);

    api_status = ENGAPIXtvEimCommitBookedEvent(xtv_booking_type, xtv_booking_strategy, &booked_xtv_event_loc, booking_commit_option, original_booking_type);
    EPGE_DBG(("ENGAPIXtvEimCommitBookedEvent_Stub: api_status[%d]", api_status));

    status = APPENGRPC_FillReturnStatus(msg, api_status);
    return status;
}

SYSTEM_STATUS ENGAPIXtvEimCancelXTVEvent_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    XSTATUS api_status = XSTATUS_ERROR;
    LOCATOR event_locator = {0};
    XTV_EVENT_CANCEL_OPTION cancel_option = XTV_EVENT_CANCEL_OPTION_NONE;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&event_locator.loc_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&event_locator.origin_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&event_locator.loc.xtv_prog_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &cancel_option);

    api_status = ENGAPIXtvEimCancelXTVEvent(&event_locator, cancel_option);
    EPGE_DBG(("ENGAPIXtvEimCancelXTVEvent_Stub: api_status[%d]", api_status));

    status = APPENGRPC_FillReturnStatus(msg, api_status);
    return status;
}

SYSTEM_STATUS ENGAPIXTVEIMIsEventBooked_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    LOCATOR event_locator = {0};
    XSTATUS api_status = XSTATUS_ERROR;
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    ULONG startTime = 0;;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&event_locator.loc_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&event_locator.origin_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &event_locator.loc.evt_ref.event_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &event_locator.loc.evt_ref.service_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &event_locator.loc.evt_ref.transport_stream_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &event_locator.loc.evt_ref.original_network_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&startTime);

    EPGE_DBG(("ENGAPIXTVEIMIsEventBooked_Stub: evt_ref[%d, %d, %d, %d, %d, %d], startTime[%d]",
        event_locator.loc_type, event_locator.origin_type, event_locator.loc.evt_ref.event_id, event_locator.loc.evt_ref.service_id,
        event_locator.loc.evt_ref.transport_stream_id, event_locator.loc.evt_ref.original_network_id, startTime));

    api_status = ENGAPIXTVEIMIsEventBooked(&event_locator, startTime, &booking_type);
    EPGE_DBG(("ENGAPIXTVEIMIsEventBooked_Stub: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    if (XSTATUS_OK == api_status)
    {
        status |= IPCUtil_SerializeUint32(msg, booking_type);
        EPGE_DBG(("ENGAPIXTVEIMIsEventBooked_Stub: booking_type[%d]", booking_type));
    }
    return status;
}

SYSTEM_STATUS ENGAPIXtvEimGetEventListEx_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    XSTATUS api_status = XSTATUS_ERROR;
    XTV_EVENT_FILTER xtv_evt_filter = {0};
    XPROGRAM_ID  xtv_evt_id_list[EPGE_NV_NUM_ALLOWED_BOOKINGS] = {0};
    XTV_EVENT_LIST xtv_evt_list = {0};
    xtv_evt_list.xtv_event_id_list = xtv_evt_id_list;
    xtv_evt_list.xtv_event_id_list_size = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_xfilter_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_xsort_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_mask);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_max_events);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_conflict_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_signup_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &xtv_evt_filter.xtv_evt_filter_record_status_mask);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_include_curr_loc);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_list_order);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &xtv_evt_filter.is_category_negated);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_UCRID);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_evt_filter.xtv_evt_filter_check_UCRID_Expiry);

    api_status = ENGAPIXtvEimGetEventListEx(&xtv_evt_filter, &xtv_evt_list);
    EPGE_DBG(("ENGAPIXtvEimGetEventList_Stub: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint32() * EPGE_NV_NUM_ALLOWED_BOOKINGS;

    status = IPCUtil_AllocateMessage(msg, msg_len, 0);
    if (status != MEMMAN_API_STATUS_OK)
    {
        return status;
    }
    status = IPCUtil_SerializeUint32(msg, api_status);
    if (XSTATUS_OK == api_status)
    {
        if (xtv_evt_list.xtv_event_id_list_size > EPGE_NV_NUM_ALLOWED_BOOKINGS)
            xtv_evt_list.xtv_event_id_list_size = EPGE_NV_NUM_ALLOWED_BOOKINGS;

        status |= IPCUtil_SerializeUint16(msg, xtv_evt_list.xtv_event_id_list_size);
        status |= IPCUtil_SerializeData(msg, (uint8_t *)xtv_evt_list.xtv_event_id_list, xtv_evt_list.xtv_event_id_list_size * IPCUtil_SizeofUint32());
        EPGE_DBG(("ENGAPIXtvEimGetEventList_Stub: xtv_event_id_list_size[%d]", xtv_evt_list.xtv_event_id_list_size));
    }
    return status;
}

SYSTEM_STATUS ENGAPIXtvEimBookedEventAccepted_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    XSTATUS api_status = XSTATUS_ERROR;
    LOCATOR booked_xtv_event_loc = {0};

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, &booked_xtv_event_loc, sizeof(LOCATOR));

    api_status = ENGAPIXtvEimBookedEventAccepted(&booked_xtv_event_loc);
    EPGE_DBG(("ENGAPIXtvEimBookedEventAccepted_Stub: api_status[%d]", api_status));

    status = APPENGRPC_FillReturnStatus(msg, api_status);
    return status;
}

static void DeSerializeBookEventParam(_in_ UBYTE *shm,
                                      _in_ XTV_BOOKABLE_EVENT *bookable_event,
                                      _in_ XTV_EVENT_BOOKING_OPTION *booking_option)
{
    USHORT size = 0;
    uint32_t event_duration = 0;

    memcpy(&bookable_event->service_info, shm, sizeof(DVB_SERVICE_INFO));
    shm += sizeof(DVB_SERVICE_INFO);

    memcpy(&bookable_event->ext_service_info.title_length, shm, IPCUtil_SizeofUint8());
    shm += IPCUtil_SizeofUint8();
    if (bookable_event->ext_service_info.title_length)
    {
        size = bookable_event->ext_service_info.title_length + 1;
        memcpy(bookable_event->ext_service_info.title, shm, size);
        shm += size;
    }

    memcpy(&bookable_event->ext_service_info.provider_length, shm, IPCUtil_SizeofUint8());
    shm += IPCUtil_SizeofUint8();
    if (bookable_event->ext_service_info.provider_length)
    {
        size =  bookable_event->ext_service_info.provider_length + 1;
        memcpy(bookable_event->ext_service_info.provider, shm, size);
        shm += size;
    }

    if(bookable_event->event_loc.loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        /* GRID_EVENT_INFO */
        memcpy(&size, shm, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();
        /* SCHEDULE_EVENT - GRID_EVENT_INFO */
        if (size)
        {
            memcpy(bookable_event->event_info.evt_grid.event_crid_info, shm, sizeof(CRID_INFO));
            shm += sizeof(CRID_INFO);
        }

        memcpy(&bookable_event->event_info.evt_grid.start_date_time, shm, sizeof(NDS_TIME));
        shm += sizeof(NDS_TIME);
        memcpy(&event_duration, shm, IPCUtil_SizeofUint32());
        bookable_event->event_info.evt_grid.event_duration = event_duration;
        shm += IPCUtil_SizeofUint32();
        memcpy(&bookable_event->event_info.evt_grid.event_id, shm, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();
        memcpy(&bookable_event->event_info.evt_grid.price, shm, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();
        memcpy(&bookable_event->event_info.evt_grid.private_data_len, shm, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();

        if (bookable_event->event_info.evt_grid.private_data_len)
        {
            memcpy(bookable_event->event_info.evt_grid.private_data_byte, shm, bookable_event->event_info.evt_grid.private_data_len);
            shm += bookable_event->event_info.evt_grid.private_data_len;
        }

        memcpy(&size, shm, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();
        if (size)
        {
            memcpy(bookable_event->event_info.evt_grid.additional_info, shm, size);
            shm += size;
        }

        memcpy(&size, shm, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();
        if (size)
        {
            memcpy(bookable_event->event_info.evt_grid.event_title, shm, size);
            shm += size;
        }

        memcpy(&size, shm, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();
        if (size)
        {
            memcpy(bookable_event->event_info.evt_grid.synopsis, shm, size);
            shm += size;
        }

        memcpy(&bookable_event->event_info.evt_grid.event_rating, shm, IPCUtil_SizeofUint8());
        shm += IPCUtil_SizeofUint8();
        memcpy(&bookable_event->event_info.evt_grid.event_content, shm, IPCUtil_SizeofUint8());
        shm += IPCUtil_SizeofUint8();
        memcpy(&bookable_event->event_info.evt_grid.user_nibble, shm, IPCUtil_SizeofUint8());
        shm += IPCUtil_SizeofUint8();
        memcpy(&bookable_event->event_info.evt_grid.flag, shm, IPCUtil_SizeofUint8());
        shm += IPCUtil_SizeofUint8();
    }
    else if(bookable_event->event_loc.loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
    {
        /* NVOD_TIME_SHIFT_EVENT */
        memcpy(&bookable_event->event_info.nvod_ts_grid_item, shm, sizeof(NVOD_TIME_SHIFT_EVENT));
        shm += sizeof(NVOD_TIME_SHIFT_EVENT);
    }

    memcpy(booking_option, shm, sizeof(XTV_EVENT_BOOKING_OPTION));
    shm += sizeof(XTV_EVENT_BOOKING_OPTION);
}
