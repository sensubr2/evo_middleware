/******************************************************************************
*           Copyright (c) 2014       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  LPS                                                 *
*  Task/Module Name    :  Remote Booking Module [EMM based]                   *
*  File Name           :  lps_remotebook.c                                    *
*  Author              :  SHIV KEDIA                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV PVR Event                *
*                      :                                                      *
*                                                                             *
*                                                                             *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_REMOTE_BOOKING
#include "string.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xpush_types.h"
#include "xsignup.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*lps_include*/
#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_util.h"
#include "lpsapi_remotebook.h"
#include "lps_init.h"
#include "lps_remotebook.h"
#include "lps_debug.h"
#include "remotebookhelper.h"

/******************************************************************************************/
/* Macros to define various remote booking mask  */
/* Set the keep flag*/
#define REMOTE_BOOK_KEEP               (0x80)
/* Book for record*/
#define REMOTE_BOOK_RECORD             (0x40)
#ifdef FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
// Remote booking initiated by operator
#define OPERATOR_INITIATED_REMOTE_BOOKING (0x20) // 0010 0000
#endif //FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
/* Book a SI event for record/remind*/
#define REMOTE_BOOK_SI_EVENT_MASK      (0x80)
/* Book for series*/
#define REMOTE_BOOK_SERIES_EVENT_MASK  (0x40)
/* XTV program ID*/
#define REMOTE_BOOK_PROGRAM_ID_MASK    (0x20)

/* Macros to extract date from Remote Booking Payload */

/* Extract Date*/
#define REMOTE_BOOK_DAY_EXTRACT_MASK    (0x001F)
/* Extract Month*/
#define REMOTE_BOOK_MONTH_EXTRACT_MASK  (0x000F)
/* Extract year*/
#define REMOTE_BOOK_YEAR_EXTRACT_MASK   (0x007F)
#define REMOTE_BOOK_DAY_SHIFT_MASK      (5)
#define REMOTE_BOOK_MONTH_SHIFT_MASK    (4)
#define ILLEGAL_SERIES_ID               (0)

/* Buffer to cache Successfull remote booking cmd id and expiry date in RAM*/
static NVRAM_REMOTE_BOOK_CONFIG f_remote_book_config_cache[EPGE_MAX_REMOTE_BOOKING];

static UBYTE f_remote_book_config_array_size = 0;
/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static BOOLEAN IsDuplicateEMM(_in_ REMOTE_BOOKING_MESSAGE *rem_book_msg);

static USHORT ClearRemoteBookConfigCache(void);

/*****************************************************************************************/

/* Function to initialize unitialized global variables */
void LPS_REMOTEBOOK_InitGlobals(void)
{
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_REMOTEBOOK_InitGlobals", "Entry"));

    memset(f_remote_book_config_cache, 0, EPGE_MAX_REMOTE_BOOKING * sizeof(NVRAM_REMOTE_BOOK_CONFIG));

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_REMOTEBOOK_InitGlobals", "Exit"));
}

/* LPS_API_REMOTEBOOK_ProcessRemoteBooking will initiate the remote booking payload
   like parsing and processing of the booking of the event      */

STATUS LPS_API_REMOTEBOOK_ProcessRemoteBooking(_in_ UBYTE *payload)
{
    REMOTE_BOOKING_MESSAGE rem_book_msg = {0};
    STATUS status =  ERROR;
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    BOOLEAN duplicate = FALSE;

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTEBOOK_ProcessRemoteBooking", "Entry"));

    rem_book_msg.cmd_payload.si_locator.title = event_title;
    status = LPS_API_REMOTEBOOK_ParsePayload(payload, &rem_book_msg, &duplicate);

    /* If EMM is succesfully parsed*/
    if ((OK == status) && (FALSE == duplicate))
    {
        switch (rem_book_msg.cmd_syntax)
        {
        case REMOTE_BOOK_SI_LOCATOR:
            status = LPS_API_REMOTEBOOK_BookEvent(&rem_book_msg);
            break;
        case REMOTE_BOOK_IP_LOCATOR:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ProcessRemoteBooking : ",
                        "REMOTE_BOOK_IP_LOCATOR PDL booking not handled in LPS/PPM status = %d ", status));
            break;
        default:
            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ProcessRemoteBooking : ", "unknown request"));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_REMOTEBOOK_ProcessRemoteBooking : ",
                    "Duplicate / Invalid Remote Booking Request!! Ignoring the EMM"));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "LPS_API_REMOTEBOOK_ProcessRemoteBooking : ",
                 "status = [%d]", status));

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTEBOOK_ProcessRemoteBooking", "Exit"));
    LPS_MUTEX_UNLOCK;

    return status;
}

/* LPS_API_REMOTEBOOK_InitCmdId will initialise the Remote Booking Command Id Cache on  */
/* box re-boot. */
STATUS LPS_API_REMOTEBOOK_InitCmdId(void)
{
    STATUS  status  = ERROR;
    UBYTE count = 0;
    NVRAM_REMOTE_BOOK_CONFIG nvram_remote_book_data[EPGE_NV_MAX_REMOTE_BOOKING] = {{0}};

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTEBOOK_InitCmdId", "Entry"));

    status = STORAGE_API_GetRemoteBookConfigList(nvram_remote_book_data);
    if (status == OK)
    {
        while ((count < EPGE_NV_MAX_REMOTE_BOOKING)&&(nvram_remote_book_data[count].cmd_id != 0))
        {
            f_remote_book_config_cache[count].cmd_id = nvram_remote_book_data[count].cmd_id;
            f_remote_book_config_cache[count].expiry_date = nvram_remote_book_data[count].expiry_date;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_REMOTEBOOK_InitCmdId ",":NVRAM [count =%d Cmd Id = %d Exp Date = %d ]",count,
                f_remote_book_config_cache[count].cmd_id,
                f_remote_book_config_cache[count].expiry_date));
            count++;
        }

        f_remote_book_config_array_size = count ;
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTEBOOK_InitCmdId", "Exit"));
    LPS_MUTEX_UNLOCK;

    return status;
}

/* Set all the elements of CMD ID array of NVRAM    */
void LPS_API_REMOTEBOOK_ResetCmdIdToDefault(void)
{
    STATUS status = ERROR;
    NVRAM_REMOTE_BOOK_CONFIG nvram_remote_book_data[EPGE_NV_MAX_REMOTE_BOOKING] = {{0}};

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTEBOOK_ResetCmdIdToDefault", "Entry"));

    status = STORAGE_API_PutRemoteBookConfigList(nvram_remote_book_data);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_REMOTEBOOK_ResetCmdIdToDefault ",":[status = %d ]",status));

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTEBOOK_ResetCmdIdToDefault", "Exit"));
    LPS_MUTEX_UNLOCK;
}

/* To update the cmd id in the cache after the booking */
STATUS LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache(_in_ REMOTE_BOOKING_MESSAGE * remote_book_msg)
{
    STATUS status = ERROR;
    USHORT count = 0;
    NVRAM_REMOTE_BOOK_CONFIG nvram_remote_book_data[EPGE_NV_MAX_REMOTE_BOOKING] = {{0}};

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache", "Entry"));

    f_remote_book_config_array_size = ClearRemoteBookConfigCache();

    /* Add the Cmd Id and expiry date to cache, */
    /* NVRAM should also be modified only if there are some changes in cache*/
    if (f_remote_book_config_array_size < EPGE_NV_MAX_REMOTE_BOOKING)
    {
        f_remote_book_config_cache[f_remote_book_config_array_size].cmd_id = remote_book_msg->cmd_id;
        f_remote_book_config_cache[f_remote_book_config_array_size].expiry_date = remote_book_msg->cmd_expiry_date;
        f_remote_book_config_array_size++;

        /* Modify the NVRAM */
        for (count = 0 ; count < EPGE_NV_MAX_REMOTE_BOOKING ; count++)
        {
            nvram_remote_book_data[count].cmd_id = f_remote_book_config_cache[count].cmd_id ;
            nvram_remote_book_data[count].expiry_date = f_remote_book_config_cache[count].expiry_date;
        }
        status = STORAGE_API_PutRemoteBookConfigList(nvram_remote_book_data);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "STORAGE_API_PutRemoteBookConfigList :","[status = %d ]",status));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache:","[status = %d ] [f_remote_book_config_array_size = %d] ",
                status, f_remote_book_config_array_size));

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache", "Exit"));
    LPS_MUTEX_UNLOCK;

    return status;
}

/* Processing of booking of the event */
static STATUS RemoteEventBooking( _in_ REMOTE_BOOKING_PAYLOAD *rem_book_payload,
    _out_ REMOTE_BOOKING_STATUS *remote_booking_status,
    _out_ LOCATOR *booked_xtv_event_loc)
{
    REMOTE_BOOKING_INFO rem_book_info = {0};
    XTV_BOOKABLE_EVENT bookable_event = {{0}};
    XTV_EVENT_BOOKING_OPTION booking_option = {0};
    LOCATOR locator = {0};
    CMD_PAYLOAD *cmd_payload = NULL;
    XSTATUS xstatus =XSTATUS_ERROR;
    BOOLEAN is_series_booking = FALSE;
    BOOLEAN is_remote_record = FALSE;
#if defined (FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING) && defined (FEATURE_SET_OPERATOR_INITIATED_REMOTE_BOOKING_EXPIRY)
    XULONG evt_start_time = 0;
    ULONG  expiration_date = 0;
#endif

    if ((NULL == rem_book_payload)
         || (NULL == remote_booking_status)
         || (NULL == booked_xtv_event_loc)
         || (NULL == rem_book_payload->cmd_payload)
         || (NULL == rem_book_payload->config_params)
         || (NULL == rem_book_payload->cmd_payload->si_locator.title))
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "RemoteEventBooking:"," Input params NULL "));
        return ERROR;
    }

    *remote_booking_status = REMOTE_BOOKING_STATUS_OK;

    cmd_payload = rem_book_payload->cmd_payload;
    is_remote_record = cmd_payload->si_locator.recording;
    is_series_booking = ((cmd_payload->si_locator.options &
        REMOTE_BOOK_SERIES_EVENT_MASK) == REMOTE_BOOK_SERIES_EVENT_MASK) ? TRUE : FALSE;

    /*Series for reminder is not allowed*/
    if ((is_remote_record == FALSE) && (is_series_booking == TRUE))
    {
        *remote_booking_status = REMOTE_BOOKING_STATUS_INVALID_REQUEST;
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     " RemoteEventBooking:","[Series booking for reminder is not allowed] "));
    }

    if (REMOTE_BOOKING_STATUS_OK == *remote_booking_status)
    {
        /* Get the DVB EVENT LOCATOR from DVB EVENT REFERENCE  */
        locator.loc_type = LOCATOR_TYPE_DVB_EVENT;
        locator.loc.evt_ref = cmd_payload->si_locator.event_ref;

        /* Populate the booking option with default values */
        booking_option.event_booking_priority = CLIENT_GetRemoteBookingPriority();

        if (is_series_booking == FALSE)
        {
#ifdef FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
            booking_option.event_booking_type = (XUSHORT)((is_remote_record == TRUE) ?
                 ((cmd_payload->si_locator.is_operator_initiated == TRUE)? XTV_BOOKING_TYPE_REMOTE_BOOK_OPERATOR_INITIATED : XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD) : XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND);
#else
            booking_option.event_booking_type = (XUSHORT)((is_remote_record == TRUE) ?
                XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD : XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND);
#endif //FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
            rem_book_info.series_id = ILLEGAL_SERIES_ID;
        }
        else
        {
            booking_option.event_booking_type = XTV_BOOKING_TYPE_SERIES;
            rem_book_info.series_id = cmd_payload->si_locator.series_id;
        }
#ifdef FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
        if(cmd_payload->si_locator.is_operator_initiated == TRUE)
        {
            /*Operator initiated remote booking will crash when we try to book the current event
            in the currently viewed service as the review buffer already has a user quota allocated and for ORB it is network quota.
            So the comparison fails and the code flow changes, leading to a crash. Ideally the disk partition type should be XQUOTA_ID_NETWORK for ORB.
            This will require design change, which will be taken care of in phase 2 of the project. So currently we are keeping the disk quota for ORB also as
            XQUOTA_ID_USER.*/
            booking_option.event_disk_partition_type = XQUOTA_ID_USER;
        }
        else
#endif //FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
        {
        booking_option.event_disk_partition_type = XQUOTA_ID_USER;
        }
        booking_option.event_disk_store_type = (cmd_payload->si_locator.keep) ?
            XTV_EVENT_DISK_STORING_TYPE_PERMANENTLY : XTV_EVENT_DISK_STORING_TYPE_NONE;

        /*Engine never uses event name comes in Payload
        so memset to null and used this memory in lps book module.*/
        memset(cmd_payload->si_locator.title, '\0', (cmd_payload->si_locator.title_length + 1));
        bookable_event.event_info.evt_grid.event_title = cmd_payload->si_locator.title;
        bookable_event.event_loc = locator;

        rem_book_info.bookable_event = &bookable_event;
        rem_book_info.booking_option = &booking_option;
        rem_book_info.config_params = rem_book_payload->config_params;

        /* Book event */
        xstatus = REMOTEBOOKHELPER_EventBooking(&rem_book_info,
            remote_booking_status, booked_xtv_event_loc);

    /* In case of operator initiated remote booking, operator can set expiry using duration field of basic event data.
            Following is the updated defination of basic event data and only valid for operator initiated remote booking.
            if (options bit 7 == '1')
            {
                start_date_time [ 5 bytes ] [ reserved ]
                parental_rating [ 1 byte ] [ reserved ]
                duration  [ 3 bytes ] [ Duration in hours till expiry, starting from the event start time ]
                title_length [ 1 byte ] [ Up to maximum length ]
                title   [ Variable ]
            }*/
#if defined (FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING) && defined (FEATURE_SET_OPERATOR_INITIATED_REMOTE_BOOKING_EXPIRY)
        if( (xstatus == XSTATUS_OK) &&
            (*remote_booking_status == REMOTE_BOOKING_STATUS_OK) &&
            (booking_option.event_booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_OPERATOR_INITIATED))
        {
            if((cmd_payload->si_locator.duration != 0) && ((uint32_t)(cmd_payload->si_locator.duration) != 0xFFFFFF))
            {
                if(XSTATUS_OK == LPS_API_XCtlgGetXTVEventStartTime(booked_xtv_event_loc,&evt_start_time))
                {
                    expiration_date = (evt_start_time + cmd_payload->si_locator.duration*3600);
                    LPS_API_XCtlgSetXTVEventExpiryDate(booked_xtv_event_loc,expiration_date);
                }
            }
            else
            {
                /*Can be used to set default expiry*/
            }
        }
#endif
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "RemoteEventBooking :",
                "xstatus = [%d] remote_booking_status = [%x] ",
                xstatus, remote_booking_status));
    }
    return OK;
}

/* To Parse the EMM received for Remote Booking */
STATUS LPS_API_REMOTEBOOK_ParsePayload(_in_ UBYTE *payload,
    _out_ REMOTE_BOOKING_MESSAGE *remote_book_msg, _out_ BOOLEAN *duplicate)
{
    STATUS status = OK;
    USHORT payload_offset = 0 ;
    USHORT title_offset = 0;
    UBYTE keep_record = 0;

  /*  "Remote Book EMM books the event"
    *
    * cmd_syntax   [ 1 byte ]  [ 0x00 XSI Locator 0x01 CRID 0x02 Manual Recording
    *              0x03 SI Locator 0x04-0xFF Reserved  ]
    *
    * cmd_id    [ 4 bytes ] [ Unique for each command sent to this STB ]
    *
    * cmd_expiry_date  [ 2 bytes ] [ The date on which the headend will cease to send this command  ]
    *
    *  command payload  [ variable ] [ Per cmd_syntax ]
    *
    *  Syntax for Command Payload for SI Locator (cmd_syntax == 03)
    *  if (cmd_syntax == 03)
    *  {
    *       Original Network ID [ 2bytes ] [ DVB EVENT REF ]
    *       Transport Stream ID [ 2bytes ]
    *       SI Service ID   [ 2bytes ]
    *       SI event_id   [ 2bytes ]
    *
    *       Keep    [ 1 bit ] [ 1=Set event to Keep ]
    *       Recording   [ 1 bit ] [ 1=Booking is for Recording, 0=Booking is for Reminder ]
    *       Reserved    [ 6 bit ]
    *
    *       options byte   [ 1 byte ] [ Bit 7: basic event data,Bit 6: series event,Bit 5: program_id available,Bit 4-0: reserved ]
    *
    *       if (options bit 7 == '1')
    *       {
    *           start_date_time [ 5 bytes ] [ Date / Time  is MJD (as per SI) ]
    *           parental_rating [ 1 byte ] [ parental_rating in SI format ]
    *           duration  [ 3 bytes ] [ event duration in BCD SI format ]
    *           title_length [ 1 byte ] [ Up to maximum length ]
    *           title   [ Variable ]
    *       }
    *
    *       if (options bit 6 == '1')
    *       {
    *           series_id  [ 2 bytes ] [series_id for series event ]
    *       }
    *
    *       if (options bit 5 == '1')
    *       {
    *           program_id  [ 4 bytes ] [ program_id for event ]
    *       }
    *  }
    *  Syntax for command payload for IP Locator (cmd_syntax == 04)
    *  if (cmd_syntax == 04)
    *  {
    *       catlogue Id [2 bytes]
    *       program Id(asset Id) [4 bytes]
    *       group program Id    [4 bytes]
    *  }
    * FOR MORE INFO PLS REFER "YES-TCN-1008-EMM Format for Remote Booking.doc"
    */

   if (payload == NULL)
   {
       LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "LPS_API_REMOTEBOOK_ParsePayload : ", "Invalid Paylod"));
        return ERROR;
   }

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTEBOOK_ParsePayload", "Entry"));

    /* Skip Action Type */
    payload_offset += sizeof(UBYTE);

    /* Command Syntax */
    PAYLOAD_COPY(&(remote_book_msg->cmd_syntax), (payload + payload_offset),
        payload_offset, (sizeof(UBYTE)));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_REMOTEBOOK_ParsePayload :","[remote_book_msg->cmd_syntax = %d]",
                remote_book_msg->cmd_syntax ));

    /* Copy the Remote Booking Command Id */
    remote_book_msg->cmd_id = 0;
    PAYLOAD_COPY(&(remote_book_msg->cmd_id), (payload + payload_offset),
        payload_offset, (sizeof(uint32_t)));
    LPS_API_UTIL_ChangeEndianLong(&(remote_book_msg->cmd_id),sizeof(uint32_t));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_REMOTEBOOK_ParsePayload :"," [remote_book_msg->cmd_id = %ld]",
                remote_book_msg->cmd_id ));

    /* Copy the Remote Booking Command Expiry Date  */
    PAYLOAD_COPY(&(remote_book_msg->cmd_expiry_date), (payload + payload_offset),
        payload_offset, (sizeof(USHORT)));
    LPS_API_UTIL_ChangeEndianShort(&(remote_book_msg->cmd_expiry_date));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_REMOTEBOOK_ParsePayload :"," [remote_book_msg->cmd_expiry_date =%ld]",
                remote_book_msg->cmd_expiry_date ));

    *duplicate = IsDuplicateEMM(remote_book_msg);

    if (FALSE == *duplicate)
    {
        if (REMOTE_BOOK_SI_LOCATOR == remote_book_msg->cmd_syntax)
        {
            /* Network ID  */
            PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.event_ref.original_network_id),
                (payload + payload_offset), payload_offset, (sizeof(USHORT)));

            LPS_API_UTIL_ChangeEndianShort(&(remote_book_msg->cmd_payload.si_locator.event_ref.original_network_id));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload :"," [remote_book_msg->cmd_payload.event_ref."
                        "original_network_id = %d ]",
                        remote_book_msg->cmd_payload.si_locator.event_ref.original_network_id));

            /* Transport Stream ID  */
            PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.event_ref.transport_stream_id),
                (payload + payload_offset), payload_offset, (sizeof(USHORT)));

            LPS_API_UTIL_ChangeEndianShort(&(remote_book_msg->cmd_payload.si_locator.event_ref.transport_stream_id));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload :"," [remote_book_msg->cmd_payload.event_ref."
                        "transport_stream_id = %d ]",
                        remote_book_msg->cmd_payload.si_locator.event_ref.transport_stream_id));

            /* SI Service ID  */
            PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.event_ref.service_id),
                (payload + payload_offset), payload_offset, (sizeof(USHORT)));

            LPS_API_UTIL_ChangeEndianShort(&(remote_book_msg->cmd_payload.si_locator.event_ref.service_id));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload :"," [remote_book_msg->cmd_payload.event_ref."
                        "service_id = %d ]",
                        remote_book_msg->cmd_payload.si_locator.event_ref.service_id));

            /* SI Event ID  */
            PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.event_ref.event_id),
                (payload + payload_offset), payload_offset, (sizeof(USHORT)));

            LPS_API_UTIL_ChangeEndianShort(&(remote_book_msg->cmd_payload.si_locator.event_ref.event_id));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload :"," [remote_book_msg->cmd_payload.event_ref."
                        "event_id = %d ]",
                        remote_book_msg->cmd_payload.si_locator.event_ref.event_id));

            /* Keep -- 1bit, Recording -- 1bit, Reserved -- 6bits */
            PAYLOAD_COPY(&(keep_record), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload:"," [ keep_record= %d ]", keep_record));

            remote_book_msg->cmd_payload.si_locator.keep = (REMOTE_BOOK_KEEP  & keep_record) >> 7;
            remote_book_msg->cmd_payload.si_locator.recording = (REMOTE_BOOK_RECORD & keep_record) >> 6;
#ifdef FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
            remote_book_msg->cmd_payload.si_locator.is_operator_initiated = (((OPERATOR_INITIATED_REMOTE_BOOKING & keep_record) >> 5) == 0);
            remote_book_msg->cmd_payload.si_locator.reserved = (UBYTE)((~(REMOTE_BOOK_KEEP | REMOTE_BOOK_RECORD | OPERATOR_INITIATED_REMOTE_BOOKING)) & keep_record);
#else
            remote_book_msg->cmd_payload.si_locator.reserved = (UBYTE)((~(REMOTE_BOOK_KEEP | REMOTE_BOOK_RECORD)) & keep_record);
#endif //FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
            /* Options */
            PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.options), (payload + payload_offset),
                payload_offset, (sizeof(UBYTE)));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload :","[ remote_book_msg->cmd_payload.options = %d]",
                        remote_book_msg->cmd_payload.si_locator.options));

            if (remote_book_msg->cmd_payload.si_locator.options & REMOTE_BOOK_SI_EVENT_MASK)
            {
                /* Remote Book Event Start Day*/
                PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.start_day), (payload + payload_offset),
                    payload_offset, (sizeof(USHORT)));

                LPS_API_UTIL_ChangeEndianShort(&(remote_book_msg->cmd_payload.si_locator.start_day));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_REMOTEBOOK_ParsePayload :"," [remote_book_msg->cmd_payload.si_locator.start_day."
                            " = %d ]", remote_book_msg->cmd_payload.si_locator.start_day));

                /* Remote Book Event Start Time*/
                PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.start_time), (payload + payload_offset),
                    payload_offset, ((sizeof(USHORT))+1));

                LPS_API_UTIL_ChangeEndianLong(&(remote_book_msg->cmd_payload.si_locator.start_time),((sizeof(USHORT))+1));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_REMOTEBOOK_ParsePayload :"," [remote_book_msg->cmd_payload.start_time"
                           " = %ld ]", remote_book_msg->cmd_payload.si_locator.start_time));

                /* Remote Book Event Parental Rating*/
                PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.parental_rating), (payload + payload_offset),
                    payload_offset,  (sizeof(UBYTE)));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_REMOTEBOOK_ParsePayload :"," [ remote_book_msg->cmd_payload.parental_rating = %d]",
                            remote_book_msg->cmd_payload.si_locator.parental_rating));

                /* Remote Book Event Duration*/
                remote_book_msg->cmd_payload.si_locator.duration = 0;
                PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.duration), (payload + payload_offset),
                    payload_offset, ((sizeof(USHORT))+1));

                LPS_API_UTIL_ChangeEndianLong(&(remote_book_msg->cmd_payload.si_locator.duration),((sizeof(USHORT))+1));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_REMOTEBOOK_ParsePayload :"," [remote_book_msg->cmd_payload.si_locator.duration = %ld]",
                            remote_book_msg->cmd_payload.si_locator.duration));

                /* Remote Book Event Title Length*/
                PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.title_length), (payload + payload_offset),
                    payload_offset, (sizeof(UBYTE)));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_REMOTEBOOK_ParsePayload :"," [ ",
                            "remote_book_msg->cmd_payload.si_locator.title_length = %d]",
                            remote_book_msg->cmd_payload.si_locator.title_length));

                /* Remote Book Event Title*/
                title_offset = remote_book_msg->cmd_payload.si_locator.title_length;
                if (remote_book_msg->cmd_payload.si_locator.title_length > EPGE_NV_MAX_EVENT_NAME_SIZE)
                {
                   remote_book_msg->cmd_payload.si_locator.title_length = EPGE_NV_MAX_EVENT_NAME_SIZE;
                }
                memcpy(remote_book_msg->cmd_payload.si_locator.title, payload + payload_offset,
                      remote_book_msg->cmd_payload.si_locator.title_length);
                payload_offset = payload_offset + title_offset;
            }

            if (remote_book_msg->cmd_payload.si_locator.options & REMOTE_BOOK_SERIES_EVENT_MASK)
            {
                /* Remote Book Event Series ID*/
                PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.series_id), (payload + payload_offset),
                    payload_offset, (sizeof(USHORT)));

                LPS_API_UTIL_ChangeEndianShort(&(remote_book_msg->cmd_payload.si_locator.series_id));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_REMOTEBOOK_ParsePayload :","[remote_book_msg->cmd_payload.si_locator.series_id = %d]",
                            remote_book_msg->cmd_payload.si_locator.series_id));
            }

            if (remote_book_msg->cmd_payload.si_locator.options & REMOTE_BOOK_PROGRAM_ID_MASK)
            {
                /* Remote Book Event Program ID*/
                remote_book_msg->cmd_payload.si_locator.prog_id = 0;
                PAYLOAD_COPY(&(remote_book_msg->cmd_payload.si_locator.prog_id), (payload + payload_offset),
                    payload_offset, (sizeof(uint32_t)));

                LPS_API_UTIL_ChangeEndianLong(&(remote_book_msg->cmd_payload.si_locator.prog_id),sizeof(uint32_t));

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPS_API_REMOTEBOOK_ParsePayload :","[remote_book_msg->cmd_payload.si_locator.prog_id = %ld]",
                            remote_book_msg->cmd_payload.si_locator.prog_id));
            }
        }
        else if (REMOTE_BOOK_IP_LOCATOR == remote_book_msg->cmd_syntax)
        {
            /* copy catalogue id of ip locator */
            PAYLOAD_COPY(&(remote_book_msg->cmd_payload.ip_locator.catalogue_id), (payload + payload_offset),
                payload_offset, (sizeof(USHORT)));

            LPS_API_UTIL_ChangeEndianShort(&(remote_book_msg->cmd_payload.ip_locator.catalogue_id));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload :","[remote_book_msg->cmd_payload.ip_locator.catalogue_id = %d]",
                        remote_book_msg->cmd_payload.ip_locator.catalogue_id));

            /* copy asset id of ip locator */
            remote_book_msg->cmd_payload.ip_locator.programme_id = 0;
            PAYLOAD_COPY(&(remote_book_msg->cmd_payload.ip_locator.programme_id), (payload + payload_offset),
                payload_offset, sizeof(uint32_t));

            LPS_API_UTIL_ChangeEndianLong(&(remote_book_msg->cmd_payload.ip_locator.programme_id),sizeof(uint32_t));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload :","[remote_book_msg->cmd_payload.ip_locator.programme_id = %ld]",
                        remote_book_msg->cmd_payload.ip_locator.programme_id));

            /* copy group program id of ip locator */
            PAYLOAD_COPY(&(remote_book_msg->cmd_payload.ip_locator.group_programme_id), (payload + payload_offset),
                payload_offset, sizeof(uint32_t));

            LPS_API_UTIL_ChangeEndianLong(&(remote_book_msg->cmd_payload.ip_locator.group_programme_id),sizeof(uint32_t));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload :","[remote_book_msg->cmd_payload.ip_locator.group_programme_id = %ld]",
                        remote_book_msg->cmd_payload.ip_locator.group_programme_id));
        }
        else
        {
            status = ERROR;
            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTEBOOK_ParsePayload : ", "Command NOT Supported"));
        }
    }
    else
    {
         status = ERROR;
         LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPS_API_REMOTEBOOK_ParsePayload : ", "Duplicate..  Not Processing EMM"));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_REMOTEBOOK_ParsePayload :","[status= %d]",status));

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTEBOOK_ParsePayload", "Exit"));
    LPS_MUTEX_UNLOCK;

    return status;
}

STATUS LPS_API_REMOTEBOOK_BookEvent(_in_ REMOTE_BOOKING_MESSAGE *rem_book_msg)
{
    REMOTE_BOOKING_CONFIG_PARAMS rem_book_client_params = {0};
    REMOTE_BOOKING_PAYLOAD rem_book_payload = {0};
    REMOTE_BOOKING_STATUS rem_booking_status = REMOTE_BOOKING_STATUS_OK;
    LOCATOR booked_xtv_event_loc = {0};
    STATUS status = ERROR;

    if (NULL == rem_book_msg)
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_REMOTEBOOK_BookEvent : ", "NULL input"));
        return status;
    }

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTEBOOK_BookEvent", "Entry"));

#ifdef FEATURE_PPV_REMOTE_BOOKING
	rem_book_client_params.ppv_event_allowed = TRUE;
#else
    rem_book_client_params.ppv_event_allowed = FALSE;
#endif/*FEATURE_PPV_REMOTE_BOOKING*/

    rem_book_client_params.xtv_commit_option =
        XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT;
    rem_book_client_params.booking_source = REMOTE_BOOKING_SOURCE_EMMG;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "LPS_API_REMOTEBOOK_BookEvent : ",
                 "Remote Booking EMM successfully parsed. Cmd Id = %ld ",
                 rem_book_msg->cmd_id));

    rem_book_payload.cmd_payload    = &rem_book_msg->cmd_payload;
    rem_book_payload.config_params  = &rem_book_client_params;
    status = RemoteEventBooking(&rem_book_payload, &rem_booking_status, &booked_xtv_event_loc);

    if (OK == status)
    {
        if ((REMOTE_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT != rem_booking_status)
              && (REMOTE_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT != rem_booking_status)
              && (REMOTE_BOOKING_STATUS_EVENT_NOT_FOUND != rem_booking_status)
              && (REMOTE_BOOKING_STATUS_COMMIT_FAILED != rem_booking_status)
              && (REMOTE_BOOKING_STATUS_UNKNOWN_ERROR != rem_booking_status)
              && (REMOTE_BOOKING_STATUS_DEVICE_NOT_ALLOWED != rem_booking_status))
        {
            status = LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache(rem_book_msg);
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPS_API_REMOTEBOOK_BookEvent : ",
                     "ERROR in remote booking. status = %d ", status));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTEBOOK_BookEvent", "Exit"));
    LPS_MUTEX_UNLOCK;
    return status;
}

static USHORT ClearRemoteBookConfigCache(void)
{
    STATUS status = ERROR ;
    USHORT count = 0;
    USHORT year = 0;
    UBYTE month = 0;
    UBYTE day = 0;
    USHORT temp_date = 0 ;
    USHORT mjd_expiry_date = 0 ;
    NDS_TIME current_time = {0};
    USHORT shift_counter = 0;
    USHORT max_remote_booking =  EPGE_NV_MAX_REMOTE_BOOKING;

    for (count = 0; (count < EPGE_NV_MAX_REMOTE_BOOKING)
        &&(f_remote_book_config_cache[count].cmd_id != 0) ; count++)
    {
        temp_date = f_remote_book_config_cache[count].expiry_date     ;
        day = temp_date & REMOTE_BOOK_DAY_EXTRACT_MASK   ;  /* Extract Day  */
        temp_date = temp_date>>REMOTE_BOOK_DAY_SHIFT_MASK    ;

        /* month is subtracted by 1 as ymdtomjd expects months from 0 - 11 */
        month = (temp_date & REMOTE_BOOK_MONTH_EXTRACT_MASK)-1 ;  /* Extract Month */

        temp_date = temp_date>>REMOTE_BOOK_MONTH_SHIFT_MASK   ;

        /* year is increased by 100 as yjdtomjd expects year starting from 1900 as 0    */
        /* and the EMM passes year in the range 0 - 99, where 0 referes to 2000 and so on   */
        year = (temp_date & REMOTE_BOOK_YEAR_EXTRACT_MASK )+100  ;  /* Extract Year  */

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "ClearRemoteBookConfigCache :","[ Day = %d, Month = %d, Year = %d ]",
                        day, month, year));

        LPS_API_UTIL_YMDToModJulienDate(&mjd_expiry_date,year,month,day);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "ClearRemoteBookConfigCache :","LPS_API_UTIL_YMDToModJulienDateMJD Returned] = %d",
                        mjd_expiry_date));

        status = APIGetLocalNdsCurrentTime(&current_time);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "ClearRemoteBookConfigCache :","[APIGetLocalNdsCurrentTime status =%d Current MJD = %d]",
                        status, current_time.mjd));

        if (current_time.mjd > mjd_expiry_date)
        {
            shift_counter = count;
            if (shift_counter == EPGE_NV_MAX_REMOTE_BOOKING -1 )
            {
                f_remote_book_config_cache[shift_counter].cmd_id =  0;
                f_remote_book_config_cache[shift_counter].expiry_date =  0;
            }
            else
            {
                if ( max_remote_booking > 0)
                {
                    for ( ; shift_counter < max_remote_booking -1 ; shift_counter++)
                    {
                        f_remote_book_config_cache[shift_counter].cmd_id =
                            f_remote_book_config_cache[shift_counter+1].cmd_id;
                        f_remote_book_config_cache[shift_counter].expiry_date  =
                            f_remote_book_config_cache[shift_counter+1].expiry_date;
                    }
                }
                f_remote_book_config_cache[shift_counter].cmd_id = 0;
                f_remote_book_config_cache[shift_counter].expiry_date = 0;
                count--;
            }
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "ClearRemoteBookConfigCache :","[ count = %d ]",count));
    return count;
}

/* IsDuplicateEMM :- It will check whether the EMM received is duplicate or not . */
static BOOLEAN IsDuplicateEMM(_in_ REMOTE_BOOKING_MESSAGE  *rem_book_msg)
{
    UBYTE counter = 0;
    BOOLEAN is_duplicate = FALSE;

    for (;counter < EPGE_NV_MAX_REMOTE_BOOKING ; counter++)
    {
        if (f_remote_book_config_cache[counter].cmd_id == rem_book_msg->cmd_id)
        {
            is_duplicate = TRUE;
            break;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "IsDuplicateEMM :", "[ is_duplicate = %d]",
                is_duplicate));
    return is_duplicate ;
}

#endif /* FEATURE_REMOTE_BOOKING */

