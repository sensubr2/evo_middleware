/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    EIT SC Storage
*  Task/Module Name    :    Core Includes
*  File Name           :    eitsc.h
*  Author              :    Lee Edwards
*  Creation Date       :    29/01/03
*
*  Description         :
*
******************************************************************************/


#ifndef __EITSC_H__
#define __EITSC_H__

/* NVOD Event manager commands and error responses */
#define NVODEV_MGR_FIND_REF_SVC         (100)
#define NVODEV_MGR_ADD_REF_SVC          (101)
#define NVODEV_MGR_UPDATE_SLOT          (102)
#define NVODEV_MGR_DELETE_REF_SVC       (103)

#define NVODEV_ERR_NO_COMMAND           (200)
#define NVODEV_ERR_LIST_FULL            (201)
#define NVODEV_ERR_SVC_DUPLICATE        (202)
#define NVODEV_ERR_SVC_NOT_FOUND        (203)

#define MAX_DVB_STRING_LENGTH           (0xFF) /* 255 bytes */


#ifndef MAX_DVB_EXTENDED_EVENT_INFO_LENGTH
/* To restrict the length of DVB Extended Info to 1024 characters */
#define MAX_DVB_EXTENDED_EVENT_INFO_LENGTH (1024UL)
#endif /* MAX_DVB_EXTENDED_EVENT_INFO_LENGTH */

/* set top bit of the name / synopsis string offset if it has been Huffman compressed */
#define EIT_STRING_COMPRESSED           (0x8000)

/*
 * Used to indicate that an array offset is
 * invalid - e.g. the end of the event chain
 * in the intermediate chunk
 */
#define EIT_DATA_INVALID                (0xffff)

/* eit data not accessible as database is being accessed for updation or flash access*/
#define EIT_DATA_NOT_ACCESSIBLE         (0xfffe)

/*          --- Flag bit from EIT_DATA_HEADER ---
 * If the "events_stored" member of an EIT_DATA_HEADER/EIT_NVOD_DATA_HEADER
 * has this bit set the block contains NVOD events only.  If not set and more than zero
 * events are stored then all events are normal events.
 */
#define EIT_DATA_FLAG_NVOD (0x8000UL)

/* because top bit of the USHORT is used to indicate if the string is compressed or not */
#define EIT_MAX_STRING_OFFSET (0x7FFFUL)

/* 16 bytes are used per CMM chunk in paperwork */
#define EIT_CMM_PER_CHUNK_OVERHEAD (16UL)

/* 100 times the running average of name length - allows us to use integer divides */
#define EIT_100_AV_NAME_LEN_SEED (22UL * 100UL)

/* 100 times the running average of synopsis length - allows us to use integer divides */
#define EIT_100_AV_SYNOPSIS_LEN_SEED (185UL * 100UL)

/* Used to calculate the largest chunk we expect to require to store all the events for one sub_table */
#define EIT_100_AV_EVENTS_PER_SUBTABLE (DIS_AVE_EVENTS_PER_DAY * 4UL * 100UL)

/* approximation of the amount of memory we want to use for events */
#define APPROX_EVENT_STORAGE_BYTES (EIT_MAX_CMM_MEM_BYTES / 2UL)

#define FOUR_DAY_SECONDS  (96UL * 60UL * 60UL)
#define EIGHT_DAY_SECONDS (192UL * 60UL * 60UL)

typedef struct
{
    UBYTE *name;
    UBYTE *synopsis;
    UBYTE name_length;
    UBYTE synopsis_length;
}SHORT_EVENT;

typedef struct
{
    USHORT event_id;
    USHORT service_id;
    USHORT original_network_id;
}NVOD_REF_EVENT_INFO;

typedef struct eit_nvod_ref_event
{
    MEMORY_TAG data_tag;
    USHORT event_offset;
}EIT_NVOD_REF_EVENT;

/*CQ 886860*/
#ifndef MAX_NUM_EPG_INFO_BYTES
#define MAX_NUM_EPG_INFO_BYTES (1)
#endif

#ifdef ENABLE_EMD_SUPPORT
typedef struct EIT_evt_norm
{
    USHORT extended_info;                /* Offset from the end of the events in an EIT_DATA chunk */
    USHORT synopsis;            /* Offset from the start of an EIT_SYNOPSIS chunk */
    USHORT event_id;
    UBYTE free_ca_mode;

/*CQ773470*/
#ifdef STORE_EITSC_ONLY_IN_CDB
    ULONG start_time;
#else
    USHORT start_time;
#endif
/*CQ789831*/
#if defined (NORTH_AMERICAN_CABLE) || defined (STORE_EITSC_ONLY_IN_CDB) || defined(NO_DURATION_ROUNDING)
    /* For US cable some events can be > 4.5 hours in length hence the ULONG */
    ULONG duration_rating;     /* 4 bits used for parental rating */
#else
    USHORT duration_rating;     /* 4 bits used for parental rating */
#endif
    UBYTE genre;
    UBYTE content;
#ifdef EPG_INFO_BITS
    UBYTE epg_info [MAX_NUM_EPG_INFO_BYTES];
#endif
#ifdef OPPV_IDENTIFIER
    CONTENT_IDENTIFIER content_identifier;
#endif
} EIT_EVT_NORM;

#else

typedef struct EIT_evt_norm
{
    USHORT extended_info;                /* Offset from the end of the events in an EIT_DATA chunk */
    USHORT synopsis;            /* Offset from the start of an EIT_SYNOPSIS chunk */
    USHORT event_id;
#if defined (ENABLE_SARFT_SUPPORT)
    UBYTE free_ca_mode;
#endif /* ENABLE_SARFT_SUPPORT */
/*CQ773470*/
#ifdef STORE_EITSC_ONLY_IN_CDB
    ULONG start_time;
#else
    USHORT start_time;
#endif
/*CQ789831*/
#if defined (NORTH_AMERICAN_CABLE) || defined (STORE_EITSC_ONLY_IN_CDB) || defined(NO_DURATION_ROUNDING)
    /* For US cable some events can be > 4.5 hours in length hence the ULONG */
    ULONG duration_rating;     /* 4 bits used for parental rating */
#else
    USHORT duration_rating;     /* 4 bits used for parental rating */
#endif
    UBYTE genre;
    UBYTE content;
#ifdef EPG_INFO_BITS
    UBYTE epg_info [MAX_NUM_EPG_INFO_BYTES];
#endif
#ifdef OPPV_IDENTIFIER
    CONTENT_IDENTIFIER content_identifier;
#endif
} EIT_EVT_NORM;

#endif


typedef struct EIT_evt_nvod
{
    MEMORY_TAG next_tss_evt_data_tag;
    USHORT next_tss_evt_num;
    USHORT event_id;
    USHORT start_time;
/*CQ789831*/
#if (defined(NORTH_AMERICAN_CABLE) ||defined(NO_DURATION_ROUNDING))
    /* For US cable some events can be > 4.5 hours in length hence the ULONG */
    ULONG duration_rating;     /* 4 bits used for parental rating */
#else
    USHORT duration_rating;     /* 4 bits used for parental rating */
#endif
    USHORT ref_event_id;
    USHORT ref_service_id;
    UBYTE ca_priv0;
    UBYTE ca_priv1;
} EIT_EVT_NVOD;

#define EIT_NORM_INTER_SIZE (sizeof(EIT_NORM_INTERMEDIATE))
#define EIT_INTER_DATA_HEADER_SIZE (sizeof(EIT_INTERMEDIATE_DATA_HEADER))
#define EIT_INTER_SYNOPSIS_HEADER_SIZE (sizeof(EIT_INTERMEDIATE_SYNOPSIS_HEADER))

/******************************************************************
 *
 *          FINAL ORDERED DATA structures
 *
 ******************************************************************/

typedef struct EIT_norm_data_header /* Only for services showing normal events - no nvod events */
{
    USHORT events_stored;
    USHORT string_space;    /*
                            * How many bytes are used for storing names
                            * allows us to do memory accounting
                            * top bit set to indicate that we have attempted compression
                            */
    USHORT day_first_event[4];
    MEMORY_TAG day_synopsis[4];
} EIT_NORM_DATA_HEADER;

typedef struct EIT_synopsis_header
{
    USHORT chunk_size;  /* Accounting again */
} EIT_SYNOPSIS_HEADER;

typedef struct EIT_nvod_data_header /* Only for services showing nvod events - no normal events */
{
    USHORT events_stored;
    USHORT service_id;
    USHORT ts_id;
    USHORT orig_net_id;
    USHORT start_date;
    USHORT day_first_event[4];
} EIT_NVOD_DATA_HEADER;

#define EIT_EVT_NORM_SIZE (sizeof(EIT_EVT_NORM))
#define EIT_EVT_NVOD_SIZE (sizeof(EIT_EVT_NVOD))
#define EIT_NORM_DATA_HEADER_SIZE (sizeof(EIT_NORM_DATA_HEADER))
#define EIT_NVOD_DATA_HEADER_SIZE (sizeof(EIT_NVOD_DATA_HEADER))
#define EIT_SYNOPSIS_HEADER_SIZE (sizeof(EIT_SYNOPSIS_HEADER))

/******************************************************************
 *
 *          INTERMEDIATE DATA structures
 *
 ******************************************************************/

typedef struct EIT_intermediate_synopsis_header
{
    MEMORY_TAG tag;         /* to enable the synopsis to be unlocked while we are building the intermediate chunk */
    USHORT chunk_size;      /* Accounting again */
    USHORT bytes_used;      /* Only used while building chunk and during intermediate chunk usage */
} EIT_INTERMEDIATE_SYNOPSIS_HEADER;

typedef struct EIT_intermediate_data_header
{
    MEMORY_TAG tag; /*
                    * Keep a record within the chunk of the tag that points to it.
                    * Intermediate chunks will be very active and short lived.  They
                    * will in the first instance be kept permenently locked.  Unlocking
                    * and locking code can be developed later if it is found that there
                    * are plenty of spare processor clock cycles!
                    */
    EIT_INTERMEDIATE_SYNOPSIS_HEADER* day_synopsis[4];
    ULONG gap_size;         /* The gap between events and strings or NVOD events and end of memory block*/
    ULONG chunk_size;       /* For accounting purposes */
    USHORT first_event;     /* Offset - The start of the chronological chain in intermediate chunk */
    USHORT events_stored;   /* Top bit could be EIT_DATA_FLAG_NVOD */
} EIT_INTERMEDIATE_DATA_HEADER;

typedef struct EIT_intermediate_norm
{
    EIT_EVT_NORM evt;
    USHORT next_event;  /*
                        * Used to sort events. Insert events into this chain in
                        * intermediate chunk, then walk chain copying events
                        * into EIT_DATA chunk in chronological order.
                        */
    USHORT start_day;   /* 0-3 used to find first event for a particular day.*/
    UBYTE extended_info_length;
    UBYTE synopsis_length;
} EIT_NORM_INTERMEDIATE;

#ifdef CIRCULAR_GUIDE_SUPPORT
/******************************************************************
 *
 *          Circular Guide structures
 *
 ******************************************************************/
typedef struct _circ_grid_window_req_
{
    GRID_WINDOW_REQ *grid_req;
    GRID_WINDOW_RESP *grid_resp;
    NDS_TIME curr_date_time;
    BOOLEAN backward_flag;
    USHORT sub_table_start_date;
    UBYTE service_offset;
} CIRC_GRID_WINDOW_REQ;

typedef struct _circ_inter_grid_evt_offset_req_
{
    NDS_TIME *grid_date_time;
    EIT_NORM_INTERMEDIATE *present_event;
    EIT_NORM_INTERMEDIATE *event_start;
    EIT_NORM_INTERMEDIATE *event_end;
    USHORT present_event_offset;
    USHORT event_start_offset;
    USHORT event_end_offset;
    UBYTE num_events_reqd;
} CIRC_INTER_GRID_EVT_OFFSET_REQ;

typedef struct _circ_norm_grid_evt_offset_req_
{
    NDS_TIME *grid_date_time;
    USHORT present_event_offset;
    USHORT request_event_offset;
    USHORT event_start_offset;
    USHORT event_end_offset;
    UBYTE num_events_reqd;
} CIRC_NORM_GRID_EVT_OFFSET_REQ;
#endif /* CIRCULAR_GUIDE_SUPPORT */


/******************************************************************
 *
 *          Function Prototypes
 *
 ******************************************************************/

/* From eitdata.c */
STATUS EitCompressCheck(DB_ACCESS_CONTROL *db_access);
void EitScSetCompRun(DB_ACCESS_CONTROL *db_access);
void EitScSetCompComplete(DB_ACCESS_CONTROL *db_access);
#ifdef ENABLE_NVOD_SUPPORT
STATUS GetNvodEvent(EIT_NVOD_REF_EVENT ref_event,
                    EIT_EVT_NVOD **event,
                    EIT_NVOD_DATA_HEADER **eit_data_header);
void GetNvodEventStartDay(EIT_NVOD_DATA_HEADER *eit_data_header,
                                 EIT_NVOD_REF_EVENT ref_event,
                                 USHORT *start_day);
#endif /* ENABLE_NVOD_SUPPORT */

/* From eitinter.c */
STATUS StoreNvodEvent(DB_ACCESS_CONTROL *db_access, EIT_EVT_NVOD *event);
STATUS StoreNormEvent(DB_ACCESS_CONTROL *db_access,
                      EIT_EVT_NORM *event,
                      SHORT_EVENT *event_info,UBYTE *content_data,USHORT content_length,
                      UBYTE* repeat_data, USHORT repeat_data_length,
                      UBYTE *xtv_record_replay_info,USHORT record_replay_info_length,
                      UBYTE *extended_info_data, USHORT extended_info_length,
                      UBYTE *bdl_data, USHORT bdl_length);


USHORT  GetEitScDays(DB_ACCESS_CONTROL *db_access);


STATUS ExtendedOffsetInExInfo(UBYTE *extended_info, UBYTE **extended_info_length);
#ifdef EITSC_SCAN_SUPPORT
STATUS GetEitscTSRefs(EITSC_SCAN_TABLE_ENTRY *eitscScanTable, USHORT *numofEntries);
#endif

#ifdef CIRCULAR_GUIDE_SUPPORT
STATUS ProcessCircularInBandEvents(UBYTE grid_flags, GRID_WINDOW_REQ *grid_req_app, GRID_WINDOW_RESP *grid_resp);
STATUS ProcessCircularInterRequest(CIRC_GRID_WINDOW_REQ *circ_grid_req, EIT_INTERMEDIATE_DATA_HEADER *inter_data);
STATUS ProcessCircularNormRequest(CIRC_GRID_WINDOW_REQ *circ_grid_req, EIT_NORM_DATA_HEADER *norm_data, UBYTE day_offset);
#endif /* CIRCULAR_GUIDE_SUPPORT */

#endif /* __EITSC_H__ */

