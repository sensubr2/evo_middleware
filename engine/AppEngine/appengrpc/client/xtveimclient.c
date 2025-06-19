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
*  File Name           :  xtveimclient.c                                      *
*  Author              :  Leon Mu											  *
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
#include "apitype.h"
#include "apiipc.h"
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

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

#ifdef _DEBUG
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

static void SerializeBookEventParam(_in_ UBYTE *shm,
                                    _in_ XTV_BOOKABLE_EVENT *bookable_event,
                                    _in_ XTV_EVENT_BOOKING_OPTION *booking_option);

XSTATUS ENGAPIXtvEimGetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator,
                                                     _out_ LOCATOR *scheduler_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t msg_len = 0u;
    uint32_t out_len = 0u;

    if ((event_locator != NULL) && (scheduler_locator != NULL))
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        out_len += sizeof(DVB_EVENT_REF);

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);
        /* event_locator should be XTV locator only */
        stat = IPCUtil_SerializeUint32(&msg, event_locator->loc_type);
        stat |= IPCUtil_SerializeUint32(&msg, event_locator->origin_type);
        stat |= IPCUtil_SerializeUint32(&msg, event_locator->loc.xtv_prog_id);
        if(stat != SERIALIZE_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIXtvEimGetXTVEventSchedulerEventLocator: Serialize failure"));
            IPCUtil_FreeMessage(&msg);
            return xstatus;
        }

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_EIM_GET_XTV_EVENT_SCHEDULER_EVENT_LOCATOR;
        xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("ENGAPIXtvEimGetXTVEventSchedulerEventLocator: xstatus[%d]", xstatus));

        if (XSTATUS_OK == xstatus)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&scheduler_locator->loc.evt_ref.event_id);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&scheduler_locator->loc.evt_ref.service_id);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&scheduler_locator->loc.evt_ref.transport_stream_id);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&scheduler_locator->loc.evt_ref.original_network_id);
        }

        IPCUtil_FreeMessage(&msg);
    }
    return xstatus;
}

XSTATUS ENGAPIXTVEIMIsEventBooked(_in_ LOCATOR *dvb_event_locator,
                                  _in_ ULONG eventStartTime,
                                  _out_ XTV_BOOKING_TYPE *booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS   stat = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    uint32_t out_len = 0u;
    const uint8_t *args = NULL;

    if ((NULL != dvb_event_locator) && (NULL != booking_type))
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += sizeof(DVB_EVENT_REF);
        msg_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint32(&msg, dvb_event_locator->loc_type);
        stat |= IPCUtil_SerializeUint32(&msg, dvb_event_locator->origin_type);
        stat |= IPCUtil_SerializeUint16(&msg, dvb_event_locator->loc.evt_ref.event_id);
        stat |= IPCUtil_SerializeUint16(&msg, dvb_event_locator->loc.evt_ref.service_id);
        stat |= IPCUtil_SerializeUint16(&msg, dvb_event_locator->loc.evt_ref.transport_stream_id);
        stat |= IPCUtil_SerializeUint16(&msg, dvb_event_locator->loc.evt_ref.original_network_id);
        stat |= IPCUtil_SerializeUint32(&msg, eventStartTime);
        if(stat != SERIALIZE_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIXTVEIMIsEventBooked: Serialize failure"));
            IPCUtil_FreeMessage(&msg);
            return xstatus;
        }

       EPGE_DBG(("ENGAPIXTVEIMIsEventBooked: evt_ref[%d %d, %d %d %d %d], startTime[%d]",
            dvb_event_locator->loc_type, dvb_event_locator->origin_type, dvb_event_locator->loc.evt_ref.event_id,
            dvb_event_locator->loc.evt_ref.service_id, dvb_event_locator->loc.evt_ref.transport_stream_id,
            dvb_event_locator->loc.evt_ref.original_network_id, eventStartTime));

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_EIM_IS_EVENT_BOOKED;
        xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (XSTATUS_OK== xstatus)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, booking_type);
            EPGE_DBG(("ENGAPIXTVEIMIsEventBooked: booking_type[%d]", *booking_type));
        }

        IPCUtil_FreeMessage(&msg);
    }
    return xstatus;
}

XSTATUS ENGAPIXtvEimBookEvent(_in_ XTV_BOOKABLE_EVENT *bookable_event,
                              _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                              _out_ LOCATOR *booked_xtv_event_loc,
                              _out_ XTV_BOOKING_STATUS *booking_state,
                              _out_ XTV_BOOKING_TYPE *old_booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS   stat = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0;
    uint32_t out_len    = 0;
    const uint8_t *args = NULL;
    ULONG unique_key    = 0;
    ULONG size          = IPCUtil_SizeofUint16();
    UBYTE*   shm        = NULL;
    UBYTE   shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};


    if ((NULL != bookable_event) && (NULL != booking_option) && (NULL != booked_xtv_event_loc)
        && (NULL != booking_state) && (NULL != old_booking_type))
    {
        msg_len += sizeof(XTV_BOOKABLE_EVENT);
        msg_len += bookable_event->ext_service_info.title_length;
        msg_len += bookable_event->ext_service_info.provider_length;

        if(bookable_event->event_loc.loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
            /* GRID_EVENT_INFO */
            msg_len += size;
            msg_len += sizeof(CRID_INFO);
            msg_len += bookable_event->event_info.evt_grid.private_data_len;
            msg_len += size; /* additional_info - nowhere used. ~1 as per the comment */
            msg_len += (strlen((const char *)bookable_event->event_info.evt_grid.event_title) + 1 + size);
            msg_len += (strlen((const char *)bookable_event->event_info.evt_grid.synopsis) + 1 + size);
        }
        else if(bookable_event->event_loc.loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
        {
            /* NVOD_TIME_SHIFT_EVENT */
            msg_len += sizeof(NVOD_TIME_SHIFT_EVENT);
        }
        else
        {
            return XSTATUS_ERROR;
        }

        msg_len += sizeof(XTV_EVENT_BOOKING_OPTION);

        APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_XTV_EIM_BOOK_EVENT, (unsigned int)unique_key);
        shm = (UBYTE *)APPENGRPC_AllocSharedMemory((const UBYTE*)shm_key, msg_len);
        size = msg_len;

        if (shm != NULL)
        {
            SerializeBookEventParam(shm, bookable_event, booking_option);

            msg_len = IPCUtil_SizeofUint32(); /* Unique key */
            msg_len += IPCUtil_SizeofUint32(); /* size */

            out_len +=sizeof(LOCATOR);
            out_len +=IPCUtil_SizeofInt32();
             out_len +=IPCUtil_SizeofUint32();

            IPCUtil_AllocateMessage(&msg, msg_len, out_len);

            stat = IPCUtil_SerializeUint32(&msg, unique_key);
            stat |= IPCUtil_SerializeUint32(&msg, size);

            if (SERIALIZE_OK == stat)
            {
                APPENGRPC_FlushSharedMemory(shm, size);

                EPGE_DBG(("ENGAPIXtvEimBookEvent(): [%d, %d, %d, %d, %d, %d, %d, %d]",
                bookable_event->event_loc.loc_type, bookable_event->event_loc.origin_type, bookable_event->event_loc.loc.evt_ref.event_id,
                bookable_event->event_loc.loc.evt_ref.service_id, bookable_event->event_loc.loc.evt_ref.transport_stream_id,
                bookable_event->event_loc.loc.evt_ref.original_network_id, booking_option->event_booking_priority, booking_option->event_booking_type));

                *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_EIM_BOOK_EVENT;
                xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
                EPGE_DBG(("ENGAPIXtvEimBookEvent: xstatus[%d]", xstatus));

                if (XSTATUS_OK == xstatus)
                {
                    args = IPCUtil_GetOutBuffer(&msg);
                    args = IPCUtil_DeSerializeData(args, (uint8_t *)booked_xtv_event_loc, sizeof(LOCATOR));
                    args = IPCUtil_DeserializeInt32(args, (int32_t *)booking_state);
                    args = IPCUtil_DeserializeUint32(args, (uint32_t *)old_booking_type);
                    EPGE_DBG(("ENGAPIXtvEimBookEvent: booking_state[%d]", *booking_state));
                }
            }
            IPCUtil_FreeMessage(&msg);
            APPENGRPC_FreeSharedMemory((const UBYTE*)shm_key);
        }
    }
    return xstatus;
}

XSTATUS ENGAPIXtvEimCommitBookedEvent( _in_ XTV_BOOKING_TYPE xtv_booking_type,
                                      _in_ XTV_BOOKING_STATUS xtv_booking_strategy,
                                      _in_ LOCATOR *booked_xtv_event_loc,
                                      _in_ XTV_EVENT_BOOKING_COMMIT_OPTION booking_commit_option,
                                      _in_ XTV_BOOKING_TYPE original_booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS   stat = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;

    if (NULL != booked_xtv_event_loc)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeUint32(&msg, xtv_booking_type);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_booking_strategy);
        stat |= IPCUtil_SerializeUint32(&msg, booked_xtv_event_loc->loc_type);
        stat |= IPCUtil_SerializeUint32(&msg, booked_xtv_event_loc->origin_type);
        stat |= IPCUtil_SerializeUint32(&msg, booked_xtv_event_loc->loc.xtv_prog_id);
        stat |= IPCUtil_SerializeUint32(&msg, booking_commit_option);
        stat |= IPCUtil_SerializeUint32(&msg, original_booking_type);
        if(stat != SERIALIZE_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIXtvEimCommitBookedEvent: Serialize failure"));
            IPCUtil_FreeMessage(&msg);
            return xstatus;
        }

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_EIM_COMMIT_BOOKED_EVENT;
        xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("ENGAPIXtvEimCommitBookedEvent: xstatus[%d]", xstatus));

        IPCUtil_FreeMessage(&msg);
    }
    return xstatus;
}

XSTATUS ENGAPIXtvEimCancelXTVEvent(_in_ LOCATOR *event_locator,
                                   _in_ XTV_EVENT_CANCEL_OPTION cancel_option)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS   stat = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;

    if (NULL != event_locator)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeUint32(&msg, event_locator->loc_type);
        stat |= IPCUtil_SerializeUint32(&msg, event_locator->origin_type);
        stat |= IPCUtil_SerializeUint32(&msg, event_locator->loc.xtv_prog_id);
        stat |= IPCUtil_SerializeUint32(&msg, cancel_option);
        if(stat != SERIALIZE_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIXtvEimCancelXTVEvent: Serialize failure"));
            IPCUtil_FreeMessage(&msg);
            return xstatus;
        }

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_EIM_CANCEL_XTV_EVENT;
        xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("ENGAPIXtvEimCancelXTVEvent: xstatus[%d]", xstatus));

        IPCUtil_FreeMessage(&msg);
    }
    return xstatus;
}

XSTATUS ENGAPIXtvEimGetEventListEx(_in_ XTV_EVENT_FILTER *xtv_evt_filter,
                                   _out_ XTV_EVENT_LIST *xtv_evt_list)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t msg_len = 0u;
    uint32_t out_len = 0u;

    if ((xtv_evt_filter != NULL) && (xtv_evt_list != NULL) && (xtv_evt_list->xtv_event_id_list != NULL))
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint16();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint16();
        out_len += IPCUtil_SizeofUint32() * EPGE_NV_NUM_ALLOWED_BOOKINGS;

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_xfilter_type);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_xsort_type);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_mask);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_max_events);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_conflict_type);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_signup_id);
        stat |= IPCUtil_SerializeUint16(&msg, xtv_evt_filter->xtv_evt_filter_record_status_mask);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_include_curr_loc);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_list_order);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->is_category_negated);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_UCRID);
        stat |= IPCUtil_SerializeUint32(&msg, xtv_evt_filter->xtv_evt_filter_check_UCRID_Expiry);
        if(stat != SERIALIZE_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIXtvEimGetEventListEx: Serialize failure"));
            IPCUtil_FreeMessage(&msg);
            return xstatus;
        }

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_EIM_GET_EVENT_LIST_EX;
        xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("ENGAPIXtvEimGetEventListEx: xstatus[%d]", xstatus));

       if (XSTATUS_OK == xstatus)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, &xtv_evt_list->xtv_event_id_list_size);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)xtv_evt_list->xtv_event_id_list, xtv_evt_list->xtv_event_id_list_size * IPCUtil_SizeofUint32());
            EPGE_DBG(("ENGAPIXtvEimGetEventListEx: xtv_event_id_list_size[%d]", xtv_evt_list->xtv_event_id_list_size));
        }

        IPCUtil_FreeMessage(&msg);
    }
    return xstatus;
}

XSTATUS ENGAPIXtvEimBookedEventAccepted(_in_ LOCATOR *booked_xtv_event_loc)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS   stat = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;

    if (NULL != booked_xtv_event_loc)
    {
        msg_len += sizeof(LOCATOR);

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeData(&msg, (uint8_t *)booked_xtv_event_loc, sizeof(LOCATOR));

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_EIM_BOOKED_EVENT_ACCEPTED;
            xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            EPGE_DBG(("ENGAPIXtvEimBookedEventAccepted: xstatus[%d]", xstatus));
        }

        IPCUtil_FreeMessage(&msg);
    }
    return xstatus;
}

static void SerializeBookEventParam(_in_ UBYTE *shm,
                                    _in_ XTV_BOOKABLE_EVENT *bookable_event,
                                    _in_ XTV_EVENT_BOOKING_OPTION *booking_option)
{
    USHORT size = 0;

    memcpy(shm, &bookable_event->event_loc, sizeof(LOCATOR));
    shm += sizeof(LOCATOR);

    memcpy(shm, &bookable_event->service_info, sizeof(DVB_SERVICE_INFO));
    shm += sizeof(DVB_SERVICE_INFO);

    memcpy(shm, &bookable_event->ext_service_info.title_length, IPCUtil_SizeofUint8());
    shm += IPCUtil_SizeofUint8();

    if (bookable_event->ext_service_info.title_length && bookable_event->ext_service_info.title)
    {
        size =  bookable_event->ext_service_info.title_length + 1;
        memcpy(shm, bookable_event->ext_service_info.title, size - 1);
        shm[size - 1] = '\0';
        shm += size;
    }

    memcpy(shm, &bookable_event->ext_service_info.provider_length, IPCUtil_SizeofUint8());
    shm += IPCUtil_SizeofUint8();

    if (bookable_event->ext_service_info.provider_length && bookable_event->ext_service_info.provider)
    {
        size =  bookable_event->ext_service_info.provider_length + 1;
        memcpy(shm, bookable_event->ext_service_info.provider, size - 1);
        shm[size - 1] = '\0';
        shm += size;
    }

    if(bookable_event->event_loc.loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        /* GRID_EVENT_INFO */
        size = 0;
        memcpy(shm, &size, IPCUtil_SizeofUint16());
        /* SCHEDULE_EVENT - GRID_EVENT_INFO */
        if (bookable_event->event_info.evt_grid.event_crid_info)
        {
            size = sizeof(CRID_INFO);
            memcpy(shm, &size, IPCUtil_SizeofUint16()); /* Memory is moved out of loop */
            memcpy(shm + IPCUtil_SizeofUint16(), &bookable_event->event_info.evt_grid.event_crid_info, sizeof(CRID_INFO));
            shm += sizeof(CRID_INFO);
        }
        shm += IPCUtil_SizeofUint16();

        memcpy(shm, &bookable_event->event_info.evt_grid.start_date_time, sizeof(NDS_TIME));
        shm += sizeof(NDS_TIME);
        memcpy(shm, &bookable_event->event_info.evt_grid.event_duration, IPCUtil_SizeofUint32());
        shm += IPCUtil_SizeofUint32();
        memcpy(shm, &bookable_event->event_info.evt_grid.event_id, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();
        memcpy(shm, &bookable_event->event_info.evt_grid.price, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();
        memcpy(shm, &bookable_event->event_info.evt_grid.private_data_len, IPCUtil_SizeofUint16());
        shm += IPCUtil_SizeofUint16();

        if (bookable_event->event_info.evt_grid.private_data_len && bookable_event->event_info.evt_grid.private_data_byte)
        {
            memcpy(shm, bookable_event->event_info.evt_grid.private_data_byte, bookable_event->event_info.evt_grid.private_data_len);
            shm += bookable_event->event_info.evt_grid.private_data_len;
        }

        size = 0;
        memcpy(shm, &size, IPCUtil_SizeofUint16());
        if (bookable_event->event_info.evt_grid.additional_info)
        {
            size = 1;
            memcpy(shm, &size, IPCUtil_SizeofUint16());
            memcpy(shm + IPCUtil_SizeofUint16(), bookable_event->event_info.evt_grid.additional_info, size);
            shm += size;
        }
        shm += IPCUtil_SizeofUint16();

        size = 0;
        memcpy(shm, &size, IPCUtil_SizeofUint16());
        if (bookable_event->event_info.evt_grid.event_title)
        {
            size = strlen((const char *)bookable_event->event_info.evt_grid.event_title) + 1;
            memcpy(shm, &size, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();
            memcpy(shm, bookable_event->event_info.evt_grid.event_title, size - 1);
            shm[size - 1] = '\0';
            shm += size;
        }
        else
        {
            shm += IPCUtil_SizeofUint16();
        }

        size = 0;
        memcpy(shm, &size, IPCUtil_SizeofUint16());
        if (bookable_event->event_info.evt_grid.synopsis)
        {
            size = strlen((const char *)bookable_event->event_info.evt_grid.synopsis) + 1;
            memcpy(shm, &size, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();
            memcpy(shm, bookable_event->event_info.evt_grid.synopsis, size - 1);
            shm[size - 1] = '\0';
            shm += size;
        }
        else
        {
            shm += IPCUtil_SizeofUint16();
        }

        memcpy(shm, &bookable_event->event_info.evt_grid.event_rating, IPCUtil_SizeofUint8());
        shm += IPCUtil_SizeofUint8();
        memcpy(shm, &bookable_event->event_info.evt_grid.event_content, IPCUtil_SizeofUint8());
        shm += IPCUtil_SizeofUint8();
        memcpy(shm, &bookable_event->event_info.evt_grid.user_nibble, IPCUtil_SizeofUint8());
        shm += IPCUtil_SizeofUint8();
        memcpy(shm, &bookable_event->event_info.evt_grid.flag, IPCUtil_SizeofUint8());
        shm += IPCUtil_SizeofUint8();
    }
    else if(bookable_event->event_loc.loc_type == LOCATOR_TYPE_DVB_TS_EVENT)
    {
        /* NVOD_TIME_SHIFT_EVENT */
        memcpy(shm, &bookable_event->event_info.nvod_ts_grid_item, sizeof(NVOD_TIME_SHIFT_EVENT));
        shm += sizeof(NVOD_TIME_SHIFT_EVENT);
    }

    memcpy(shm, booking_option, sizeof(XTV_EVENT_BOOKING_OPTION));
    shm += sizeof(XTV_EVENT_BOOKING_OPTION);
}
